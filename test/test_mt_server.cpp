#include "test_utils.hpp"

#include "btye/app.hpp"
#include "btye/invoke.hpp"
#include "btye/mt_server.hpp"
#include "btye/sleep.hpp"

#include <hidi/h2client.hpp>

#include <atomic>
#include <chrono>
#include <map>
#include <system_error>

using namespace std::chrono_literals;
using btye::local_actor;
using btye::localhost;
using btye::test::id_server;

// по запросу на каждом новом соединении (свой h2client)
static btye::task<std::map<char, int>> ask(btye::internet_address addr, int connections) {
  std::map<char, int> answers;
  for (int i = 0; i < connections; ++i) {
    btye::h2client client(addr, nullptr, {}, btye::local_io_ref());
    btye::http_response rsp =
        co_await client.send_request(btye::http_request{.path = "/"}, btye::deadline_after(5s));
    ++answers[rsp.body_strview().at(0)];
    co_await client.graceful_stop();
  }
  co_return answers;
}

APP_TEST("mt_server: connections distributed over actors", .actors_count = 3) {
  btye::mt_server<id_server> server;
  co_await server.start(nullptr);
  btye::internet_address addr = server.listen_home(localhost());
  std::map<char, int> answers = co_await btye::invoke_on(1, [&] { return ask(addr, 6); });
  co_await server.shutdown();
  REQUIRE((answers == std::map<char, int>{{'0', 2}, {'1', 2}, {'2', 2}}));
}

APP_TEST("mt_server: only chosen actors", .actors_count = 3) {
  size_t n = 0;
  btye::mt_server<id_server> server([&n] noexcept { return 1 + n++ % 2; });
  co_await server.start(nullptr);
  btye::internet_address addr = server.listen_home(localhost());
  std::map<char, int> answers = co_await btye::invoke_on(1, [&] { return ask(addr, 4); });
  co_await server.shutdown();
  REQUIRE((answers == std::map<char, int>{{'1', 2}, {'2', 2}}));
}

APP_TEST("mt_server: listen from another actor, error returns to the caller", .actors_count = 3) {
  bool error_on_caller = false;
  btye::mt_server<id_server> server;
  co_await server.start(nullptr);
  co_await btye::jump_on_actor(2);
  btye::internet_address addr = co_await server.listen(localhost());
  REQUIRE(local_actor()->id() == 2);
  // адрес не этой машины (TEST-NET-1): исключение на вызывающем акторе
  try {
    (void)co_await server.listen(btye::make_addr("192.0.2.1"));
  } catch (std::exception&) {
    error_on_caller = local_actor()->id() == 2;
  }
  std::map<char, int> answers = co_await btye::invoke_on(1, [&] { return ask(addr, 3); });
  co_await server.shutdown();
  REQUIRE(error_on_caller);
  REQUIRE((answers == std::map<char, int>{{'0', 1}, {'1', 1}, {'2', 1}}));
}

APP_TEST("mt_server: stopped in the servers phase of the stop", .actors_count = 3) {
  btye::mt_server<id_server> server;
  co_await server.start(nullptr);
  btye::internet_address addr = server.listen_home(localhost());
  std::map<char, int> answers = co_await btye::invoke_on(1, [&] { return ask(addr, 3); });
  btye::request_stop();
  co_await btye::wait_stopped();
  // уже остановлен фазой: явная остановка ничего не делает, разрушение без неё
  co_await server.shutdown();
  REQUIRE((answers == std::map<char, int>{{'0', 1}, {'1', 1}, {'2', 1}}));
}

APP_TEST("mt_server: concurrent shutdowns - one stop, others wait for its end", .actors_count = 3) {
  btye::mt_server<id_server> server;
  co_await server.start(nullptr);
  (void)server.listen_home(localhost());
  std::atomic_size_t returned = 0;
  // каждый вернулся на свой актор, когда серверы уже остановлены
  co_await btye::invoke_on_all([&]() -> btye::task<void> {
    size_t id = local_actor()->id();
    co_await server.shutdown();
    if (local_actor()->id() == id)
      ++returned;
  });
  REQUIRE(returned == 3);
  // остановка приложения его уже не трогает
  btye::request_stop();
  co_await btye::wait_stopped();
}

APP_TEST("mt_server: destroyed while running is terminated in the background", .actors_count = 3) {
  {
    btye::mt_server<id_server> server;
    co_await server.start(nullptr);
    btye::internet_address addr = server.listen_home(localhost());
    std::map<char, int> answers = co_await btye::invoke_on(1, [&] { return ask(addr, 3); });
    REQUIRE(answers.size() == 3);
  }
  // остановка идёт в фоне и держит циклы: приложение закончится после неё
}

// конструктор с дополнительным аргументом после контекста
struct tagged_server : btye::h2server {
  char tag;

  tagged_server(btye::server_ssl_context_ptr ssl, btye::h2server_options opts, btye::any_io_context io,
                char tag)
      : btye::h2server(std::move(ssl), std::move(opts), std::move(io)), tag(tag) {
  }

  dd::task<btye::http_response> handle_request(btye::http_request, btye::request_context) override {
    btye::http_response rsp{.status = 200};
    rsp.body.push_back(btye::byte_t(tag));
    co_return rsp;
  }
};

APP_TEST("mt_server: extra arguments of the server constructor", .actors_count = 2) {
  btye::mt_server<tagged_server> server;
  co_await server.start(nullptr, {}, 'x');
  btye::internet_address addr = server.listen_home(localhost());
  std::map<char, int> answers = co_await btye::invoke_on(1, [&] { return ask(addr, 2); });
  co_await server.shutdown();
  REQUIRE((answers == std::map<char, int>{{'x', 2}}));
}

// запрос к run_server на `port` (повторяется, пока сервер не слушает), затем остановка приложения
static btye::task<void> ask_and_stop(unsigned short port, std::string& answer) {
  btye::h2client client(btye::endpoint("127.0.0.1", port), nullptr, {}, btye::local_io_ref());
  btye::deadline_t d(5s);
  while (answer.empty() && !d.is_reached()) {
    try {
      btye::http_response rsp = co_await client.send_request(btye::http_request{.path = "/"}, d);
      answer = rsp.body_strview();
    } catch (...) {
    }
    if (answer.empty())
      (void)co_await btye::sleep(1ms);
  }
  co_await client.graceful_stop();
  btye::request_stop();
}

// считает созданные экземпляры, на акторе 0 запускает ask_and_stop
struct run_server_probe : btye::h2server {
  run_server_probe(btye::server_ssl_context_ptr ssl, btye::h2server_options o, btye::any_io_context io,
                   std::atomic_int& constructed, unsigned short port, std::string& answer)
      : btye::h2server(std::move(ssl), std::move(o), std::move(io)) {
    ++constructed;
    if (local_actor()->id() == 0)
      btye::run_in_background(ask_and_stop(port, answer));
  }

  dd::task<btye::http_response> handle_request(btye::http_request, btye::request_context) override {
    btye::http_response rsp{.status = 200};
    std::string body = "ok";
    rsp.body = btye::http_body(std::span(body));
    co_return rsp;
  }
};

TEST("run_server: server on each actor, serves until the application stops") {
  constexpr unsigned short port = 47322;
  std::atomic_int constructed = 0;
  std::string answer;
  // ссылки - std::ref, как в mt_server::start
  int code = btye::run_server<run_server_probe>(btye::localhost(port), btye::test::actors(3), nullptr,
                                                btye::h2server_options::hardened(), std::ref(constructed),
                                                port, std::ref(answer));
  REQUIRE(code == 0 && constructed == 3 && answer == "ok");
}

REGISTER_TEST_LISTENER(moko3::gtest_listener);
MOKO3_MAIN;

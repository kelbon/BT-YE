# Tests

`btye/testing.hpp` on top of [moko3](https://github.com/kelbon/moko3)

```cpp
#include <moko3/moko3.hpp>
#include <btye/testing.hpp>

BTYE_TEST("kv: put, get", .actors_count = 3) {
  btye::mt_server<kv_store> server;
  hidi::internet_address addr = co_await btye::testing::start_local(server);
  kv::client cli{btye::client_to(addr)};
  ...
  REQUIRE(co_await btye::testing::wait_until([&] { return done; }, 5s));
}

REGISTER_TEST_LISTENER(moko3::gtest_listener);
MOKO3_MAIN;
```

- `BTYE_TEST(NAME, app_options fields...)` - a moko3 `TEST`, the body is the application's `main`. An exception from
  the body (including `REQUIRE`) fails the test. `SECTION` and `GENERATE` work in the body: each case is a new `run`
- `start_local(server, args...)` - `start(args...)` and `listen` on 127.0.0.1 with a free port, returns the address
- `wait_until(pred, timeout, period = 1ms)` - calls `pred()` (`bool` or `task<bool>`, for example a request) until
  it returns `true`. `false` - the wait timed out
- `run_test(options, body)` - the same as `BTYE_TEST`, without moko3
- `localhost()` - 127.0.0.1 with port 0, for your own `listen`

```cpp
// wait until the run finishes
REQUIRE(co_await btye::testing::wait_until([&]() -> btye::task<bool> {
  auto r = co_await cli.send(api::getRun{...}, hidi::deadline_after(5s));
  co_return r.body.status == "done";
}, 10s));
```

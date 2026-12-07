#pragma once

#include <string>
#include <unordered_map>

#include <btye/per_actor.hpp>
#include <btye/app.hpp>

#include "kv/server.hpp"

// Ключи поделены между акторами: ключом владеет актор hash(key) % числа акторов. Сервер на каждом акторе
// хранит свои ключи, за чужими идёт к серверу владельца через container().invoke_on
struct kv_store : kv::server, btye::per_actor_peer<kv_store> {
  std::unordered_map<std::string, std::string> values;

  using kv::server::server;

  btye::task<btye::http_response> handle(kv::getValue, btye::http_request, btye::request_context) override;
  btye::task<btye::http_response> handle(kv::putValue, btye::http_request, btye::request_context) override;
  btye::task<btye::http_response> handle(kv::deleteValue, btye::http_request, btye::request_context) override;
  btye::task<btye::http_response> handle(kv::getSize, btye::http_request, btye::request_context) override;
};

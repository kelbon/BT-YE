// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 kelbon (github.com/kelbon)

#pragma once

#include <hidi/asio/ssl_context.hpp>
#include <hidi/h2client.hpp>
#include <hidi/h2server.hpp>
#include <svarg/backend/cxx/support/operations.hpp>
#include <svarg/errors.hpp>

namespace btye::h2 {

using hidi::headers_vector;
using hidi::http_body;
using hidi::http_header;
using hidi::http_method_e;
using hidi::http_request;
using hidi::http_response;
using hidi::stream_body_maker_t;
using hidi::streaming_body_t;

using hidi::client_request_context;
using hidi::request_context;

// время
using hidi::deadline_after;
using hidi::deadline_t;
using hidi::duration_t;

// адреса
using hidi::endpoint;
using hidi::internet_address;
using hidi::server_endpoint;

using hidi::h2client;
using hidi::h2client_options;
using hidi::h2server;
using hidi::h2server_options;

// TLS
using hidi::client_ssl_context_ptr;
using hidi::make_ssl_context_for_client;
using hidi::make_ssl_context_for_server;
using hidi::server_ssl_context_ptr;

// для нетипизированного middleware (raw_client)
using hidi::on_data_part_fn_ptr;
using hidi::on_header_fn_ptr;
using svarg::cxx::client_ref;
// статус < 0 у ответа клиента - ошибка транспорта (CANCELED, TIMEOUT...), бросает rethrow_if_bad()
using hidi::reqerr_e;
using hidi::status_t;

// ответ целиком, ошибка транспорта - исключение
using svarg::cxx::send_buffered;

// операции сгенерированного API
using svarg::content_type_params;
using svarg::cxx::from_request;
using svarg::cxx::make_request;
using svarg::cxx::make_response;
using svarg::cxx::make_response_headers;
using svarg::cxx::ready_response;

// ошибки разбора и проверки значений по схеме
using svarg::error_code;
using svarg::parse_error;
using svarg::serialize_error;
using svarg::validate_error;

// для типизированной middleware надо специализировать svarg::cxx::operation_hooks<Op>

}  // namespace btye::h2

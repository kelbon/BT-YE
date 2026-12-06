# Server and clients

## Code from a spec

`btye_generate_cxx` - [svarg_generate_cxx](https://github.com/kelbon/svarg/blob/main/docs/en/openapi2cxx.md), in
which handlers return `btye::task`, and the target links btye:

```cmake
btye_generate_cxx(
    TARGET    kv_api
    SPECS_DIR ${CMAKE_CURRENT_SOURCE_DIR}
    OUT_DIR   ${CMAKE_CURRENT_BINARY_DIR}/generated
    SPECS     kv.yaml
)
```

What is generated - the svarg [server](https://github.com/kelbon/svarg/blob/main/docs/en/cxx_server.md) and
[client](https://github.com/kelbon/svarg/blob/main/docs/en/cxx_client.md)

## mt_server

`mt_server<S>` creates a server `S` on each actor. One actor listens (the one on which `start` was called), the
accepted connections are distributed to all, round-robin by default

```cpp
btye::mt_server<kv_store> server;
co_await server.start(ssl, hidi::h2server_options::hardened(), args...);
hidi::internet_address addr = server.listen_home({.addr = {boost::asio::ip::address_v4::any(), 8080}});
```

- the constructor of `S` receives `(ssl, options, io, args...)`
- `listen_home(endpoint)` - on the `start` actor, `listen(endpoint)` - from any. They return the address (with the
  port, if it was 0)
- `shutdown(deadline)` - graceful stop. When the application stops, the server stops by itself, in the `servers` phase
- your own choice of the actor for a connection - `mt_server(choose)`, `choose() -> size_t` is called on the `start`
  actor

The servers on the actors are a `per_actor<S>`: `S` can inherit `per_actor_peer<S>` and go to the servers of other
actors via `container()`, and `per_actor_shutdown(S&)` is called on stop after the responses to the current
requests

```cpp
struct my_server : api::server, btye::per_actor_peer<my_server> {
  config cfg;

  my_server(hidi::server_ssl_context_ptr ssl, hidi::h2server_options o, hidi::any_io_context io, config c)
      : api::server(std::move(ssl), std::move(o), std::move(io)), cfg(std::move(c)) {
  }
  ...
};
```

Note: the server inherits `hidi::h2server`, and inside the handlers its names (`run`, `stop`, `listen`...) hide the
types and functions with the same names. Write them with the namespace

## Clients

`btye::client_to(endpoint, params)` - a client from the current actor's pool: one connection per address and
parameters, an unused one is closed after `idle_timeout`. The generated client is built on top of it:

```cpp
api::client cli{btye::client_to(addr)};
api::getItem::result_t r = co_await cli.send(api::getItem{...}, hidi::deadline_after(5s));
```

- `client_params::ssl` - TLS, `src_addr` - the address to connect from
- pool settings - `app_options::connection_pool`
- the pool is stopped in the `clients` phase, after it `client_to` throws an exception

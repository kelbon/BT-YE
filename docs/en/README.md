# BT-YE

[![HTTP Arena H/2](https://img.shields.io/endpoint?url=https://http-arena.com/badge/bt-ye/h2-mem.json&labelColor=2e7d32&color=ffd700)](https://http-arena.com/board/http2/#type=experimental&tuned=0&mem=1)

A framework for HTTP/2 services in C++23: a thread per core (actor), coroutines, server and client from an OpenAPI spec.
Coroutines - [kelcoro](https://github.com/kelbon/kelcoro), HTTP/2 - [hidi](https://github.com/kelbon/hidi),
OpenAPI -> C++ - [svarg](https://github.com/kelbon/svarg)

[Русская версия](../../README.md)

## Hello world

`hello.yaml`:

```yaml
openapi: 3.1.0
info: {title: hello, version: "1.0"}
paths:
  /hello/{name}:
    get:
      operationId: getHello
      parameters:
        - {name: name, in: path, required: true, schema: {type: string}}
      responses:
        "200":
          description: greeting
          content:
            application/json:
              schema:
                type: object
                required: [message]
                properties:
                  message: {type: string}
```

`main.cpp`:

```cpp
#include <btye/app.hpp>

#include "hello/server.hpp"

// `run_server` will create one instance for each actor (thread per core)
struct service : hello::server {
  using hello::server::server;

  btye::task<btye::http_response> handle(hello::getHello op, btye::http_request, btye::request_context) override {
    hello::getHello::response_200 rsp;
    rsp.body.message = "hello, " + op.path.name;
    co_return svarg::cxx::make_response(std::move(rsp));
  }
};

int main() {
  return btye::run_server<service>(btye::localhost(8080));
}
```

`CMakeLists.txt`:

```cmake
set(CMAKE_CXX_STANDARD 23)
include(cmake/CPM.cmake)
CPMAddPackage(NAME btye GITHUB_REPOSITORY kelbon/BT-YE GIT_TAG v1.0.1)

# codgen from hello.yaml
btye_generate_cxx(
    TARGET    hello_api
    SPECS_DIR ${CMAKE_CURRENT_SOURCE_DIR}
    OUT_DIR   ${CMAKE_CURRENT_BINARY_DIR}/generated
    SPECS     hello.yaml
)
add_executable(hello main.cpp)
target_link_libraries(hello PRIVATE hello_api)
```

## Documentation

- [Actors](actors.md) - startup, transitions between actors, per_actor, background tasks, stopping
- [Server and clients](server.md) - generation from a spec, mt_server, client_to
- [Tests](testing.md) - BTYE_TEST, wait_until
- [Task tracing](tracing.md) - coroutine stacks when debugging

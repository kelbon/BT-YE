# Task tracing

With tracing, each `btye::task` remembers who awaits it, where it was created, where it was started and which
`co_await` it is suspended on. Task stacks can be printed at any moment: from code or from a debugger

CMake option `BTYE_TRACE_TASKS`:

- `DEBUG` (default) - only in a Debug build
- `ON` - always
- `OFF` - never, `btye::task` without overhead

```cpp
std::string s = btye::make_trace(co_await dd::this_coro::context);  // the current task's stack
std::string all = btye::local_actor_trace();                        // all stacks of the current actor
```

From a debugger (gdb, lldb, cppvsdbg): `btye_print_actor(id)` prints all stacks of actor `id`

The stack of a test from [examples/kv](../../examples/kv) waiting for a server response (function names are
shortened):

```
task stack (actor 0):
  #0 dd::task<...> svarg::cxx::noexport::receive_response(...) [ctx 0x556cc11815f0]
     at svarg/backend/cxx/support/operations.hpp:742
  #1 btye::task<kv::getValue::result_t> get(kv::client&, std::string) [ctx 0x556cc117f820]
     at examples/kv/test_store.cpp:23
  #2 btye::task<void> btye_test_26_26(moko3::section_info*) [ctx 0x556cc117e728]
     at examples/kv/test_store.cpp:30
  #3 btye::testing::run_test(...)::<lambda()> [ctx 0x556cc117e690]
     at btye/testing.hpp:27
  ^ root
```

If unfinished tasks remain by the end of `run`, their stacks are printed to stderr

Tracing limitations:

- a task moves between actors only via `jump_on` (and what is built on it) and cannot go out to a non-actor thread

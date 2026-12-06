# Actors

`btye::run(options, foo)` starts actors - threads, each with its own event loop. The calling thread is actor 0,
`foo` runs on it. `run` returns when the stop has finished, with the code returned by `foo`

```cpp
btye::task<int> foo() {
  ...
  co_await btye::wait_stopped();
  co_return 0;
}

int main() {
  return btye::run({.actors_count = 4}, foo);
}
```

`app_options`:

- `actors_count` - 0 means the number of cores
- `handle_interrupt` - SIGINT/SIGTERM (Ctrl+C) call `request_stop`
- `handle_crash` - on a crash prints the signal and the stack
- `connection_pool` - a client pool on each actor (for `client_to`), nullopt - no pool
- `offload_pool` - a thread pool for blocking calls (for `offload`), nullopt - no pool
- `name_threads` - actor threads are named actor_1, actor_2...

btye coroutines are `btye::task<T>`. An actor's data is used only on its thread, no synchronization is needed.
Other actors' data is accessed by moving to their actor

## Transitions between actors

- `co_await btye::jump_on(actor)`, `jump_on_actor(id)` - continue on another actor
- `co_await btye::invoke_on(id, fn)` - `fn()` (or a task) on actor `id`, the result or exception - on the current one
- `invoke_on_all(fn)`, `invoke_on_others(fn)` - on all actors in parallel, each has its own copy of `fn`
- `map_reduce_on_all(map, reduce)` - `map()` on each, the results are reduced as a tree, `reduce` only needs to be
  associative
- `btye::when_any(tasks...)` - like `dd::when_any`, but continues on the same actor
- `yield()` - let the actor's other tasks go ahead

`local_actor()` - the actor of the current thread, `all_actors()`, `get_actor(id)`, `actor::id()`

```cpp
// sum of the cache sizes of all actors (caches - per_actor<cache>, see below)
size_t count = co_await btye::map_reduce_on_all([&] { return caches.local().size(); }, std::plus<>{});
```

## An object on each actor

`per_actor<T>` creates a `T` on each actor (on its thread and in its memory):

```cpp
btye::per_actor<cache> caches;
co_await caches.start(args...);  // T(args...) on each
caches.local().get(key);         // the current actor's instance
co_await caches.invoke_on(2, [](cache& c) { c.clear(); });
co_await caches.stop();          // required before destruction
```

- `per_actor_shutdown(T&) -> task<void>` (found by ADL) - asynchronous stop of an instance in `stop`
- the base `per_actor_peer<T>` gives `container()` - access to the instances of other actors
- an argument `std::ref(other)` (`per_actor<U>`) is passed as the current actor's `U&`, `per_actor_param{fn}` - as
  `fn()` on each

## Actor variables

`actor::locals()` - a key -> value of any type dictionary, each actor has its own. It is destroyed at the end of
`run`, after the background tasks

```cpp
btye::actor& a = btye::local_actor_ref();
cache& c = a.get_or_emplace_local<cache>("my.cache", args...);  // created on first access
cache* p = a.get_local<cache>("my.cache");                       // nullptr - not present
```

## Background tasks

`run_in_background(task)` starts a task on the current actor, nobody waits for it. An exception is written to the
log. While a background task is running, the actors do not finish

## Blocking calls

`co_await btye::offload(fn)` executes `fn()` in a thread pool, the result - on the original actor. For what must not
be done on an actor: reading files, heavy computations, blocking libraries

## Waiting and cancellation

- `co_await btye::sleep(d)` - `true` the time is up, `false` canceled by the actor's stop
- `sleep(d, abort_source)` - the same, and also canceled by `abort_source::request_abort()`
- `actor::stop_source()` is canceled at the beginning of the stop

## Stopping

`request_stop()` or Ctrl+C: on all actors `stopped() == true` and `stop_source()` is canceled, then the
`stop_phases_e` phases in order, each on all actors:

- `first`
- `servers` - servers stop accepting requests and wait for the current ones
- `clients` - client pools
- `last`

Your own phase handler - `actor::on_stop(phase, handler)`, it is called while the returned subscription is alive

`wait_stopped()` returns after all phases. Background tasks may still run after it: if they use what `main`
destroys, `stop_background()` is needed before the destruction

```cpp
btye::per_actor<cache> caches;  // background tasks use it
...
co_await btye::wait_stopped();
co_await btye::stop_background();
co_await caches.stop();
co_return 0;
```

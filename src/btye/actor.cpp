// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 kelbon (github.com/kelbon)

#include "btye/actor.hpp"

#include <stdexcept>

#include <kelcoro/job.hpp>

#include "btye/utils/log_exception.hpp"

namespace btye {

dd::job do_background_task(actor& home, dd::gate::holder h, task<void> t) {
  try {
    co_await std::move(t);
  } catch (...) {
    log_exception("background task", std::current_exception());
  }
  co_await jump_on(home);
}

void actor::run_in_background(task<void> t, dd::source_location l) {
  assert(local_actor() == this && "run_in_background must be called on the actor's thread");
  if (background_gate.is_closed())
    throw std::runtime_error("btye: background tasks are stopped");
#if BTYE_TRACE_TASKS
  t.get_context()->started = l;
#endif
  (void)do_background_task(*this, background_gate.hold(), std::move(t));
}

stop_subscription actor::on_stop(stop_phases_e p, aa::move_only_fn<task<void>()> fn) {
  assert(local_actor() == this && "on_stop must be called on the actor's thread");
  if (is_stopped)
    throw std::runtime_error("on_stop called after the stop started");
  stop_subscription sub(std::move(fn));
  stop_handlers[size_t(p)].push_back(sub);
  return sub;
}

void run_in_background(task<void> t, dd::source_location l) {
  local_actor_ref().run_in_background(std::move(t), l);
}

}  // namespace btye

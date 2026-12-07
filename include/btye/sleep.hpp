// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 kelbon (github.com/kelbon)

#pragma once

#include <hidi/utils/deadline.hpp>

#include "btye/abort_source.hpp"
#include "btye/task.hpp"
#include "btye/h2.hpp"

namespace btye {

// Ждёт `d` на текущем акторе. true - время вышло, false - отменено: остановкой актора (actor::stop_source)
// или `as`. Если отменено до вызова, возвращает false сразу
task<bool> sleep(duration_t d);
task<bool> sleep(duration_t d, abort_source& as);

}  // namespace btye

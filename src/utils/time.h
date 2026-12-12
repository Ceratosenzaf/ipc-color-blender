#pragma once

#include "../types.h"

Time getNow();
Time getElapsed(Time start);

template <typename Fn>
void setInterval(Fn callback, Time interval) {
  static Time lastExecution = 0;

  Time now = getNow();

  if (now - lastExecution >= interval) {
    lastExecution = now;
    callback();
  }
}
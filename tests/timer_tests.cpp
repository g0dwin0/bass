#include <cstdio>

#include "timer.hpp"

int main() {
  Timer timer;
  timer.tick(1);
  if (timer.counter != 0) {
    std::fputs("Disabled timer advanced\n", stderr);
    return 1;
  }

  timer.ctrl.timer_start_stop = true;
  timer.start_delay           = 2;
  timer.tick(2);
  if (timer.counter != 0 || timer.start_delay != 0) {
    std::fputs("Timer advanced during its start delay\n", stderr);
    return 1;
  }

  timer.tick(1);
  if (timer.counter != 1) {
    std::fputs("Timer missed the first cycle after its start delay\n", stderr);
    return 1;
  }

  timer.counter      = 0xFFFF;
  timer.reload_value = 0x1234;
  timer.tick(1);
  if (timer.counter != timer.reload_value) {
    std::fputs("Timer failed to reload on overflow\n", stderr);
    return 1;
  }
}

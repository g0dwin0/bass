#pragma once
// #include "common/stopwatch.hpp"
#include "core/bus.hpp"
#include "core/cpu.hpp"
#include "core/dma.hpp"
#include "core/pak.hpp"
#include "core/ppu.hpp"
#include "sched/sched.hpp"
#include "timer.hpp"

struct AGB {
  Scheduler scheduler;
  ARM7TDMI cpu = {};
  PPU ppu      = {};
  Bus bus      = {};
  Pak pak      = {};
  APU apu      = {};

  // Stopwatch stopwatch;

  std::array<DMAContext, 4> dma_channels = {
      {{bus, 0}, {bus, 1}, {bus, 2}, {bus, 3}}
  };
  std::array<Timer, 4> timers;

  std::atomic<bool> active = true;

  AGB();
  // ~AGB();

  void check_for_dma();
  void tick_timers(u64 cycles);
  void system_loop();
  void step();

  bool start_timing_cond_met(const DMAContext& ch) const;
};

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <stdexcept>

#include "cpu.hpp"

using Clock = std::chrono::steady_clock;

void measure(ARM7TDMI& cpu, CPU_MODE mode, u32 opcode) {
  constexpr u32 iterations = 5'000'000;
  std::array<double, 9> samples{};
  cpu.regs.CPSR.STATE_BIT = mode;

  auto run = [&] {
    cpu.regs.r[0]    = 0;
    const auto start = Clock::now();
    for (u32 i = 0; i < iterations; ++i)
      cpu.execute(opcode);
    const auto elapsed = std::chrono::duration<double>(Clock::now() - start).count();
    if (cpu.regs.r[0] != iterations) throw std::runtime_error("Incorrect ADD result");
    return iterations / elapsed / 1e6;
  };

  run();
  for (auto& sample : samples)
    sample = run();
  std::ranges::sort(samples);
  std::printf("%s ADD: %.2f million instructions/s (range %.2f to %.2f)\n", mode == ARM_MODE ? "ARM" : "THUMB", samples[samples.size() / 2], samples.front(), samples.back());
}

int main() {
  ARM7TDMI cpu;
  measure(cpu, ARM_MODE, 0xE2900001);
  measure(cpu, THUMB_MODE, 0x3001);
}

#include "apu.hpp"

#include "bus.hpp"
#include "common.hpp"

static constexpr i32 SAMPLE_RATE = 350;

#ifndef SYSTEM_TEST_MODE

void APU::tick(u32 cycles) {
  sample_rate -= cycles;
  if (sample_rate <= 0) {
    sample(FIFO_CHANNEL::FIFO_A);
    sample(FIFO_CHANNEL::FIFO_B);

    sample_rate += SAMPLE_RATE;
  }
}
void APU::sample(const FIFO_CHANNEL ch) {
  i8 l = 0;
  i8 r = 0;

  switch (ch) {
    case FIFO_CHANNEL::FIFO_A: {
      if (FIFO_A.empty()) {
        l = 0;
        r = 0;
      } else {
        l = FIFO_A.front();
        r = l;
        l = sound_registers.SOUNDCNT_H.dma_sound_a_enable_left ? l : 0;
        r = sound_registers.SOUNDCNT_H.dma_sound_a_enable_right ? r : 0;

        FIFO_A.pop();
      }
      break;
    }
    case FIFO_CHANNEL::FIFO_B: {
      if (FIFO_B.empty()) {
        l = 0;
        r = 0;
      } else {
        l = FIFO_B.front();
        r = l;
        l = sound_registers.SOUNDCNT_H.dma_sound_b_enable_left ? l : 0;
        r = sound_registers.SOUNDCNT_H.dma_sound_b_enable_right ? r : 0;
        FIFO_B.pop();
      }
      break;
    }
  }

  audio_buf[write_pos++] = l;
  audio_buf[write_pos++] = r;

  if (write_pos == 1024) {
    SDL_PutAudioStreamData(stream, audio_buf.data(), 1024 * sizeof(i8));
    write_pos = 0;
  }
}
#endif

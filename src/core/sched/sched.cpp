#include "sched/sched.hpp"

#include "agb.hpp"
#include "bus.hpp"

void Scheduler::schedule(EventType e, u64 when) { event_queue.push({e, when}); }

bool Scheduler::step(AGB& agb) {
  bool frame_ready = false;
  while (!event_queue.empty() && agb.bus.cycles_elapsed >= event_queue.top().timestamp) {
    const auto [type, timestamp] = event_queue.top();
    event_queue.pop();
    switch (type) {
      case EventType::VBLANK: {
        agb.ppu.display_fields.DISPSTAT.set_vblank();
        agb.ppu.db.swap_buffers();
        frame_ready = true;
        agb.ppu.reset_sprite_layer();

        if (agb.ppu.display_fields.DISPSTAT.VBLANK_IRQ_ENABLE) {
          agb.bus.request_interrupt(INTERRUPT_TYPE::LCD_VBLANK);
        }
        agb.check_for_dma();

        schedule(EventType::VBLANK, timestamp + (197120 + (1232 * 68)));
        break;
      }
      case EventType::HBLANK_START: {
        agb.ppu.display_fields.DISPSTAT.set_hblank();

        if (agb.ppu.display_fields.DISPSTAT.HBLANK_IRQ_ENABLE) {
          agb.bus.request_interrupt(INTERRUPT_TYPE::LCD_HBLANK);
        }
        agb.check_for_dma();
        schedule(EventType::HBLANK_END, timestamp + 226);
        break;
      }
      case EventType::HBLANK_END: {
        agb.ppu.display_fields.DISPSTAT.reset_hblank();
        agb.ppu.step();
        if (agb.ppu.display_fields.VCOUNT.LY == 227) {
          agb.ppu.display_fields.VCOUNT.LY = 0;
          agb.ppu.display_fields.DISPSTAT.reset_vblank();
        } else {
          agb.ppu.display_fields.VCOUNT.LY++;
          if (agb.ppu.display_fields.VCOUNT.LY == 227) {
            agb.ppu.latched_bg2x = agb.ppu.display_fields.BG2X.INTEGER_PORT;
            agb.ppu.latched_bg2y = agb.ppu.display_fields.BG2Y.INTEGER_PORT;

            agb.ppu.latched_bg3x = agb.ppu.display_fields.BG3X.INTEGER_PORT;
            agb.ppu.latched_bg3y = agb.ppu.display_fields.BG3Y.INTEGER_PORT;
          }
        }

        agb.ppu.display_fields.DISPSTAT.VCOUNT_MATCH_FLAG = agb.ppu.display_fields.VCOUNT.LY == agb.ppu.display_fields.DISPSTAT.LYC;

        if (agb.ppu.display_fields.DISPSTAT.V_COUNTER_IRQ_ENABLE && agb.ppu.display_fields.DISPSTAT.VCOUNT_MATCH_FLAG) {
          agb.bus.request_interrupt(INTERRUPT_TYPE::LCD_VCOUNT_MATCH);
          agb.check_for_dma();
        }

        schedule(EventType::HBLANK_START, timestamp + 1006);
        break;
      }
      default: assert(0);
    }
  }
  return frame_ready;
}

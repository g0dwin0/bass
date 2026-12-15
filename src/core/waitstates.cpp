#include "bus.hpp"

#include <cassert>
#include <cstdlib>

u8 Bus::get_rom_cycles_by_waitstate(const ACCESS_TYPE access_type, const WAITSTATE ws) const {
  switch (access_type) {
    case ACCESS_TYPE::SEQUENTIAL: {
      switch (ws) {
        case WAITSTATE::WS0: {
          switch (system_control.WAITCNT.WS0_SECOND_ACCESS) {
            case 0: return 2;
            case 1: return 1;
            default: assert(0);
          }
        }
        case WAITSTATE::WS1: {
          switch (system_control.WAITCNT.WS1_SECOND_ACCESS) {
            case 0: return 4;
            case 1: return 1;
            default: assert(0);
          }
        }
        case WAITSTATE::WS2: {
          switch (system_control.WAITCNT.WS2_SECOND_ACCESS) {
            case 0: return 8;
            case 1: return 1;
            default: assert(0);
          }
        }
      }
      break;
    }
    case ACCESS_TYPE::NON_SEQUENTIAL: {
      switch (ws) {
        case WAITSTATE::WS0: {
          switch (system_control.WAITCNT.WS0_FIRST_ACCESS) {
            case 0: return 4;
            case 1: return 3;
            case 2: return 2;
            case 3: return 8;
            default: assert(0);
          }
        }
        case WAITSTATE::WS1: {
          switch (system_control.WAITCNT.WS1_FIRST_ACCESS) {
            case 0: return 4;
            case 1: return 3;
            case 2: return 2;
            case 3: return 8;
            default: assert(0);
          }
        }
        case WAITSTATE::WS2: {
          switch (system_control.WAITCNT.WS2_FIRST_ACCESS) {
            case 0: return 4;
            case 1: return 3;
            case 2: return 2;
            case 3: return 8;
            default: assert(0);
          }
        }
      }
      assert(0);
    }
    default: assert(0);
  }

  std::abort();
}
u8 Bus::get_wram_waitstates() const { return (15 - system_control.wait_control_wram); }

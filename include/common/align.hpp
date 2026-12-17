#pragma once
#include "../enums.hpp"
[[nodiscard]] static constexpr u32 align(const u32 value, const ALIGN_TO align_to) {
  if (align_to == ALIGN_TO::WORD) {
    return value & ~3;
  } else {
    return value & ~1;
  }
}
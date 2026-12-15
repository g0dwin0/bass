#pragma once

#include <climits>
#define CONCAT(x, y) x##y
#define EXPAND(x, y) CONCAT(x, y)
#define RESERVED EXPAND(reserved, __LINE__)

#include <cassert>
#include <fstream>
#include <stdexcept>
#include <vector>

#include "common/defs.hpp"
#include "spdlog/spdlog.h"

inline std::vector<u8> read_file(const std::string& filename, size_t minimum, size_t maximum) {
  std::ifstream file(filename, std::ios::binary | std::ios::ate);
  if (!file) throw std::runtime_error("Cannot open " + filename);

  const std::streamoff size = file.tellg();
  if (size < 0 || static_cast<size_t>(size) < minimum || static_cast<size_t>(size) > maximum) {
    throw std::runtime_error(fmt::format("Invalid size for {} ({} bytes, expected {} to {})", filename, size, minimum, maximum));
  }

  std::vector<u8> bytes(static_cast<size_t>(size));
  file.seekg(0);
  if (!file.read(reinterpret_cast<char*>(bytes.data()), size)) throw std::runtime_error("Cannot read " + filename);
  return bytes;
}

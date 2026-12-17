#include <chrono>
#include <cstring>
#include <filesystem>
#include <stdexcept>

#include "agb.hpp"

namespace fs = std::filesystem;

void expect_failure(auto operation) {
  try {
    operation();
  } catch (const std::runtime_error&) {
    return;
  }
  throw std::runtime_error("Expected operation to fail");
}

static_assert(sizeof(ScreenBlockEntryMode0) == 2);
static_assert(sizeof(PPU::OAM_Entry) == 8);

void check_core() {
  AGB agb{};
  std::vector<u8> rom(191);
  expect_failure([&] { agb.pak.load_data(rom); });
  rom.resize(1024);
  std::memcpy(rom.data(), "\xfe\xff\xff\xea", 4);
  std::memcpy(rom.data() + 0xAC, "TEST", 4);
  std::memcpy(rom.data() + 0xC0, "EEPROM_V", 8);
  agb.pak.load_data(rom);

  auto* initial = agb.ppu.db.disp_buf;
  agb.run_frame();
  if (agb.ppu.db.disp_buf == initial || !agb.ppu.display_fields.DISPSTAT.VBLANK_FLAG) throw std::runtime_error("First VBlank missed");
  agb.run_frame();
  if (agb.ppu.db.disp_buf != initial || agb.bus.cycles_elapsed < 197120 + 280896) throw std::runtime_error("Second frame missed");

  auto& eeprom  = agb.pak.eeprom.data;
  eeprom.back() = 0x0123456789ABCDEF;
  agb.pak.save();
  eeprom.back() = 0;
  agb.pak.load_data(rom);
  if (eeprom.back() != 0x0123456789ABCDEF) throw std::runtime_error("EEPROM restore failed");

  const std::string path = "saves/TEST.sav";
  const auto first       = read_file(path, 8192, 8192);
  eeprom.front()         = 1;
  agb.pak.save();
  const auto original = read_file(path, 8192, 8192);
  if (original == first) throw std::runtime_error("Existing save was not replaced");
  std::ofstream(path + ".tmp").put('x');
  eeprom.back() = 0;
  expect_failure([&] { agb.pak.save(); });
  if (read_file(path, 8192, 8192) != original) throw std::runtime_error("Failed write changed the previous save");

  fs::resize_file(path, 512);
  expect_failure([&] { agb.pak.load_data(rom); });
  agb.pak.save();
  if (fs::file_size(path) != 512) throw std::runtime_error("Unsupported save was overwritten");
}

int main() {
  const auto cwd = fs::current_path();
  const auto dir = fs::temp_directory_path() / ("bass-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
  if (!fs::create_directory(dir)) return 1;
  fs::current_path(dir);
  int result = 0;
  try {
    check_core();
  } catch (const std::exception& error) {
    fmt::println(stderr, "{}", error.what());
    result = 1;
  }
  fs::current_path(cwd);
  fs::remove_all(dir);
  return result;
}

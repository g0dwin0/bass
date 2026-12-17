#include "core/pak.hpp"

#include <regex>

#ifdef _WIN32
#include <windows.h>
#endif

#include "common.hpp"
#include "flash.hpp"

void Pak::load_data(std::vector<u8>& file_vector) {
  if (file_vector.size() < sizeof(info.header_bytes) || file_vector.size() > data.size()) throw std::runtime_error("Invalid ROM size");
  std::memcpy(data.data(), file_vector.data(), file_vector.size());

  for (size_t i = 0; i < sizeof(info.header_bytes); i++) {
    info.header_bytes[i] = file_vector.at(i);
  }

  info.cartridge_save_type = get_cartridge_type();

  if (info.cartridge_save_type == CartridgeType::FLASH512) {
    flash_controller.manufacturer_id = 0x32;
    flash_controller.device_id       = 0x1B;
    info.uses_flash                  = true;
  }
  if (info.cartridge_save_type == CartridgeType::FLASH1M) {
    flash_controller.manufacturer_id = 0x62;
    flash_controller.device_id       = 0x13;
    info.uses_flash                  = true;
  }

  log_cart_info();

  load_save();
};

CartridgeType Pak::get_cartridge_type() const {
  const std::string rom_str(reinterpret_cast<const char*>(data.data()), data.size());

  for (const auto& [type, regex] : cart_type_lookup_regex_map) {
    if (std::regex_search(rom_str, regex)) {
      return type;
    }
  }

  return CartridgeType::UNKNOWN;
}

void Pak::log_cart_info() const {
  pak_logger->info("GAME TITLE:       {:.12}", info.game_title);
  pak_logger->info("GAME CODE:        {:.4}", info.game_code);
  pak_logger->info("MAKER CODE:       {:.2}", info.maker_code);
  pak_logger->info("SOFTWARE VERSION: {}", info.software_version);
  pak_logger->info("CARTRIDGE SAVE TYPE: {}", cart_type_lookup_map.at(info.cartridge_save_type));
}

std::span<u8> Pak::save_bytes() {
  if (info.cartridge_save_type == CartridgeType::EEPROM) {
    return {reinterpret_cast<u8*>(eeprom.data.data()), eeprom.data.size() * sizeof(u64)};
  }
  return SRAM;
}

void Pak::load_save() {
  save_path.clear();
  const auto type = info.cartridge_save_type;
  if (type == CartridgeType::UNKNOWN) return;

  const std::string code(info.game_code, GAME_CODE_LENGTH);
  if (!std::regex_match(code, std::regex("[A-Za-z0-9]{4}"))) {
    pak_logger->warn("Invalid cartridge code, saving disabled");
    return;
  }

  const auto path = std::filesystem::path("saves") / (code + ".sav");
  auto bytes      = save_bytes();
  save_size       = bytes.size();
  if (std::filesystem::exists(path)) {
    const auto file        = read_file(path.string(), 1, bytes.size());
    const bool small_sram  = type == CartridgeType::SRAM && file.size() == 0x8000;
    const bool small_flash = (type == CartridgeType::FLASH || type == CartridgeType::FLASH512) && file.size() == 0x10000;
    if (file.size() != bytes.size() && !small_sram && !small_flash) {
      throw std::runtime_error("Unsupported save size for " + path.string());
    }
    std::ranges::copy(file, bytes.begin());
    save_size = file.size();
    pak_logger->info("Loaded {}", path.string());
  }
  save_path = path;
}

void Pak::save() {
  if (save_path.empty()) return;
  std::filesystem::create_directories(save_path.parent_path());
  auto temp = save_path;
  temp += ".tmp";
#ifdef _WIN32
  const auto file = CreateFileW(temp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (file == INVALID_HANDLE_VALUE) throw std::runtime_error("Cannot create " + temp.string());
  DWORD written       = 0;
  const bool complete = WriteFile(file, save_bytes().data(), static_cast<DWORD>(save_size), &written, nullptr) && written == save_size;
  if (!CloseHandle(file) || !complete || !MoveFileExW(temp.c_str(), save_path.c_str(), MOVEFILE_REPLACE_EXISTING)) {
    DeleteFileW(temp.c_str());
    throw std::runtime_error("Cannot write " + save_path.string());
  }
#else
  std::ofstream out(temp, std::ios::binary | std::ios::noreplace);
  if (!out) throw std::runtime_error("Cannot create " + temp.string());
  try {
    out.exceptions(std::ios::failbit | std::ios::badbit);
    out.write(reinterpret_cast<const char*>(save_bytes().data()), save_size);
    out.close();
    std::filesystem::rename(temp, save_path);
  } catch (...) {
    out.exceptions(std::ios::goodbit);
    out.close();
    std::error_code ignored;
    std::filesystem::remove(temp, ignored);
    throw;
  }
#endif
}

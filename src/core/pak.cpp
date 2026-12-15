#include "core/pak.hpp"

#include <regex>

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

void Pak::load_save() {
  std::string save_path = fmt::format("./saves/{:.4}.sav", info.game_code);
  pak_logger->debug("save path: {}", save_path);
  if (std::filesystem::exists(save_path)) {
    std::ifstream save(save_path, std::ios::binary);

    auto save_vec = read_file(save_path, 1, SRAM.size());

    switch (info.cartridge_save_type) {
      case CartridgeType::EEPROM: {
        // std::memcpy(eeprom.data.data(), save_vec.data(), save_vec.size());
        break;
      }
      case CartridgeType::SRAM:
      case CartridgeType::FLASH:
      case CartridgeType::FLASH512:
      case CartridgeType::FLASH1M: std::ranges::copy(save_vec, SRAM.begin()); break;

      case CartridgeType::UNKNOWN: break;
    }
    pak_logger->info("save file loaded");
  } else {
    pak_logger->info("no save file found");
  }
}
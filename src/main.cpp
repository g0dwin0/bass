#include <spdlog/cfg/env.h>

#include "agb.hpp"
#include "bus.hpp"
#include "cli11/CLI11.hpp"
#include "common.hpp"
#include "frontend/window.hpp"

int main(int argc, char** argv) try {
  spdlog::cfg::load_env_levels();
  CLI::App app{"", "bass"};
  std::string filename;
  std::string bios = "roms/magic.bin";
  app.add_option("-f,--file", filename, "path to ROM")->required();
  app.add_option("--bios", bios, "path to GBA BIOS")->capture_default_str();
  CLI11_PARSE(app, argc, argv);

  AGB agb{};
  agb.bus.BIOS = read_file(bios, agb.bus.BIOS.size(), agb.bus.BIOS.size());
  auto file    = read_file(filename, sizeof(agb.pak.info.header_bytes), MAX_ROM_SIZE);
  agb.pak.load_data(file);
  Frontend f{&agb};
  std::thread system = std::thread(&AGB::system_loop, &agb);

  while (f.state.running) {
    f.handle_events();
    f.render_frame();
  }
  f.shutdown();

  agb.active = false;
  system.join();
  agb.pak.save();

  return 0;
} catch (const std::exception& error) {
  spdlog::error("{}", error.what());
  return 1;
}

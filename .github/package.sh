#!/usr/bin/env bash
set -euo pipefail

mkdir -p dist/licenses
cp "$1" LICENSE README.md dist/
cp build/release/_deps/sdl-src/LICENSE.txt dist/licenses/SDL3.txt
cp build/release/_deps/imgui-src/LICENSE.txt dist/licenses/ImGui.txt
cp build/release/_deps/spdlog-src/LICENSE dist/licenses/spdlog.txt
cp build/release/_deps/spdlog-src/include/spdlog/fmt/bundled/fmt.license.rst dist/licenses/fmt.txt
sed '/^#pragma once/,$d' lib/cli11/CLI11.hpp > dist/licenses/CLI11.txt

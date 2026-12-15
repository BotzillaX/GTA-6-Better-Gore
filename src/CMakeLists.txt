# Better Gore (GTA VI, ScriptHook VI plugin) - GPL-3.0-or-later, see ../LICENSE.
# Build: D:\gta6-mods\vorlagen\bauen.ps1 -Mod <this mod folder>
# or by hand in a VS 2022 "vcvars64" shell:
#   cmake -S src -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DSHVI_SDK_ROOT=<scripthook-vi source tree>
#   cmake --build build && ctest --test-dir build --output-on-failure
# Output: build/shvi/plugins/better_gore.asi -> <game>\shvi\plugins\ (vorlagen\installieren.ps1)
#
# Sources (template derived 10.12.2026 from working mods, see vorlagen\README.md):
#   whole file                     - gta6-mods\fertig\notwehr\src\CMakeLists.txt:1-18 (confirmed in game)
#   shvi_add_mod / SIM_ARGS / test - SDK sdk\cmake\ShviMod.cmake:100-103, 140-143, 174-180
#   VERSION + MOD_VERSION define   - [eigene Loesung] single version source for bauen.ps1 and the log line
cmake_minimum_required(VERSION 3.24)
project(better_gore VERSION 0.24.0 LANGUAGES C CXX)

set(SHVI_SDK_ROOT "D:/VIctory-build/shvi-core-bfb9a3e/src" CACHE PATH "ScriptHook VI source tree (tested: commit bfb9a3e)")
include(${SHVI_SDK_ROOT}/sdk/cmake/ShviMod.cmake)

enable_testing()
shvi_add_mod(better_gore
  SOURCES better_gore.cpp
  INCLUDES ${CMAKE_CURRENT_SOURCE_DIR}
  DEFINES MOD_VERSION="${PROJECT_VERSION}"
  NO_INSTALL
  SIM_ARGS --frames 120 --bind-all --expect "better-gore: geladen v" --expect "better-gore: gestartet" --expect "staerke-selbsttest: ok"
           --expect "better-gore: treffer-grenzen: hand=80/40 unterarm=140/70 oberarm=180/90 fuss=100/50 unterschenkel=200/100 oberschenkel=250/125")
target_compile_options(better_gore PRIVATE /W4)

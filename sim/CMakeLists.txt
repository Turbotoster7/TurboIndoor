# TurboIndoor on the computer: your display code (main/display) compiled against the
# TurboESP32Helper simulator SDK, so you can see what the panel would show without the board.
#
# Open the helper's Simulator page, choose this folder and press Build + Run. The helper
# passes TURBO_SIM_SDK itself. By hand:
#   cmake -S sim -B sim/build/windows -G Ninja -DTURBO_SIM_SDK=<TurboESP32Helper>/sim-sdk
#   cmake --build sim/build/windows && sim/build/windows/turboindoor-sim
# (the helper builds in build/windows, build/linux or build/macos, one folder per system)
#
# Add new source files from main/ to add_executable() below as you write them (for example
# display/blocks/blocks.cpp). Wi-Fi, MQTT, NVS and the console are not simulated: sim_main.cpp
# takes their place and feeds the display from lines you type.
cmake_minimum_required(VERSION 3.24)
project(turboindoor_sim C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_EXTENSIONS ON)        # gnu++23, like the ESP-IDF build (gnu++2b)

if(NOT TURBO_SIM_SDK)
    message(FATAL_ERROR "Set TURBO_SIM_SDK to TurboESP32Helper's sim-sdk folder (the helper does this for you).")
endif()

# Your real configuration: CONFIG_HUB75_* and the rest come from sdkconfig, and the esp-hub75
# types from the downloaded component (run idf.py build once so managed_components exists).
set(TURBO_SIM_SDKCONFIG "${CMAKE_CURRENT_SOURCE_DIR}/../sdkconfig" CACHE FILEPATH "")
set(TURBO_SIM_HUB75_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../managed_components/esphome__esp-hub75/include" CACHE PATH "")
add_subdirectory("${TURBO_SIM_SDK}" turbo_sim)

set(MAIN "${CMAKE_CURRENT_SOURCE_DIR}/../main")
set(PARSER "${CMAKE_CURRENT_SOURCE_DIR}/../components/layout_parser")
add_executable(turboindoor-sim
    sim_main.cpp
    "${MAIN}/display/display.cpp"
    "${MAIN}/display/parseLayout/layout.cpp"
    "${MAIN}/display/blocks/blocks.cpp"
    "${PARSER}/layout_parser.cpp"
)
target_include_directories(turboindoor-sim PRIVATE
    "${MAIN}"
    "${MAIN}/display"
    "${MAIN}/display/parseLayout"
    "${MAIN}/display/blocks"
    "${PARSER}/include"
)
target_link_libraries(turboindoor-sim PRIVATE turbo_sim::sim turbo_sim::hub75 turbo_sim::cjson)
turbo_sim_app(turboindoor-sim)

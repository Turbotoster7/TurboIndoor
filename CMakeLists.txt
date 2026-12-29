cmake_minimum_required(VERSION 3.16)
# Telemetry for TurboESP32Helper (memory, tasks, both cores, Wi-Fi), from the repo next to this
# one. Optional: without that folder the project builds as before.
set(TURBO_HELPER_DIR "${CMAKE_CURRENT_LIST_DIR}/../TurboESP32Helper/firmware/turbo_helper")
if(EXISTS "${TURBO_HELPER_DIR}")
    list(APPEND EXTRA_COMPONENT_DIRS "${TURBO_HELPER_DIR}")
endif()

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
set(PROJECT_VER "1.0.0")
project(TurboFreak)
idf_component_get_property(hub75_lib esphome__esp-hub75 COMPONENT_LIB)
target_compile_options(${hub75_lib} PRIVATE -Wno-error=format)
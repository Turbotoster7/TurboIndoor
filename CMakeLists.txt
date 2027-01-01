cmake_minimum_required(VERSION 3.16)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
set(PROJECT_VER "1.0.8")
# Goes to the server next to TurboFreak.bin. Written here, so it always matches the version inside the .bin
file(WRITE "${CMAKE_BINARY_DIR}/version.txt" "${PROJECT_VER}")
project(TurboFreak)
idf_component_get_property(hub75_lib esphome__esp-hub75 COMPONENT_LIB)
target_compile_options(${hub75_lib} PRIVATE -Wno-error=format)
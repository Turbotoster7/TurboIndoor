cmake_minimum_required(VERSION 3.16)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(TurboFreak)
idf_component_get_property(hub75_lib esphome__esp-hub75 COMPONENT_LIB)
target_compile_options(${hub75_lib} PRIVATE -Wno-error=format)
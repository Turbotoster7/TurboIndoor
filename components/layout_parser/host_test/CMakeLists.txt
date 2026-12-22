# Tests of layout_parser on the PC (plain CMake, not ESP-IDF). In a terminal after export.ps1:
#   cmake -S . -B build -G Ninja
#   cmake --build build
#   ctest --test-dir build --output-on-failure
cmake_minimum_required(VERSION 3.16)
project(layout_parser_test C CXX)

if(NOT DEFINED ENV{IDF_PATH})
    message(FATAL_ERROR "IDF_PATH is not set: run export.ps1 from ESP-IDF first.")
endif()
file(TO_CMAKE_PATH "$ENV{IDF_PATH}/components" IDF_COMPONENTS)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)            # tells the editor where cJSON and Unity are
enable_testing()

add_executable(test_layout_parser
    test_layout_parser.cpp
    ../layout_parser.cpp                        # the same file the ESP32 will use
    "${IDF_COMPONENTS}/json/cJSON/cJSON.c"
    "${IDF_COMPONENTS}/unity/unity/src/unity.c"
)
target_include_directories(test_layout_parser PRIVATE
    ../include
    "${IDF_COMPONENTS}/json/cJSON"
    "${IDF_COMPONENTS}/unity/unity/src"
)
target_compile_options(test_layout_parser PRIVATE -Wall -Wextra)
if(MINGW)
    target_link_options(test_layout_parser PRIVATE -static)   # do not pick up a wrong libstdc++ DLL from PATH
endif()

add_test(NAME layout_parser COMMAND test_layout_parser)

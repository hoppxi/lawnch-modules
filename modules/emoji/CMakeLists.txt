cmake_minimum_required(VERSION 3.17)
project(lawnch-emoji VERSION 0.2.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT TARGET Lawnch::LawnchModuleApi)
  find_package(LawnchModuleApi REQUIRED)
endif()

if(NOT DEFINED LAWNCH_MODULES_COMMON_DIR)
  set(LAWNCH_MODULES_COMMON_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../common")
endif()

find_package(Python3 REQUIRED COMPONENTS Interpreter)

set(EMOJI_JSON "${CMAKE_CURRENT_SOURCE_DIR}/data/emoji.json")
set(EMOJI_GEN_SCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/scripts/gen_emoji_table.py")
set(EMOJI_GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(EMOJI_GENERATED_HPP "${EMOJI_GENERATED_DIR}/emoji_data.hpp")

add_custom_command(
  OUTPUT "${EMOJI_GENERATED_HPP}"
  COMMAND "${Python3_EXECUTABLE}" "${EMOJI_GEN_SCRIPT}" "${EMOJI_JSON}" "${EMOJI_GENERATED_HPP}"
  DEPENDS "${EMOJI_JSON}" "${EMOJI_GEN_SCRIPT}"
  COMMENT "Generating constexpr emoji table"
)

add_library(lawnch_mod_emoji SHARED
  src/emoji_search.cpp
  src/emoji_module.cpp
  "${EMOJI_GENERATED_HPP}"
)

set_target_properties(lawnch_mod_emoji PROPERTIES
  OUTPUT_NAME "lawnch-emoji"
  LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
)

target_include_directories(lawnch_mod_emoji PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/src"
  "${EMOJI_GENERATED_DIR}"
  "${LAWNCH_MODULES_COMMON_DIR}"
)

target_link_libraries(lawnch_mod_emoji PRIVATE Lawnch::LawnchModuleApi)

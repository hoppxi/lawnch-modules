cmake_minimum_required(VERSION 3.17)
project(lawnch-calculator VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT TARGET Lawnch::LawnchModuleApi)
  find_package(LawnchModuleApi REQUIRED)
endif()

if(NOT DEFINED LAWNCH_MODULES_COMMON_DIR)
  set(LAWNCH_MODULES_COMMON_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../common")
endif()

add_library(lawnch_mod_calculator SHARED
  src/lexer.cpp
  src/evaluator.cpp
  src/calc_module.cpp
)

set_target_properties(lawnch_mod_calculator PROPERTIES
  OUTPUT_NAME "lawnch-calculator"
  LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
)

target_include_directories(lawnch_mod_calculator PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/src"
  "${LAWNCH_MODULES_COMMON_DIR}"
)

target_link_libraries(lawnch_mod_calculator PRIVATE Lawnch::LawnchModuleApi)

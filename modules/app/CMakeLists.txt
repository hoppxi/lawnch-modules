cmake_minimum_required(VERSION 3.17)
project(lawnch-app VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT TARGET Lawnch::LawnchModuleApi)
  find_package(LawnchModuleApi REQUIRED)
endif()

if(NOT DEFINED LAWNCH_MODULES_COMMON_DIR)
  set(LAWNCH_MODULES_COMMON_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../common")
endif()

find_package(TBB QUIET)

add_library(lawnch_mod_app SHARED
  src/desktop_entry.cpp
  src/app_index.cpp
  src/app_module.cpp
)

set_target_properties(lawnch_mod_app PROPERTIES
  OUTPUT_NAME "lawnch-app"
  LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
)

target_include_directories(lawnch_mod_app PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/src"
  "${LAWNCH_MODULES_COMMON_DIR}"
)

target_link_libraries(lawnch_mod_app PRIVATE Lawnch::LawnchModuleApi)

if(TBB_FOUND)
  target_link_libraries(lawnch_mod_app PRIVATE TBB::tbb)
  target_compile_definitions(lawnch_mod_app PRIVATE HAS_TBB=1)
endif()

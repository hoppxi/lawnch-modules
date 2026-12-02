cmake_minimum_required(VERSION 3.17)
project(lawnch-modules VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(LawnchModuleApi REQUIRED)
set(LAWNCH_MODULES_COMMON_DIR "${CMAKE_CURRENT_SOURCE_DIR}/common")

set(LAWNCH_MODULES
  app
  bin
  calculator
  clipboard
  command
  emoji
  files
  files-nav
  google
  powermenu
  wallpapers
  youtube
)

foreach(mod IN LISTS LAWNCH_MODULES)
  add_subdirectory("modules/${mod}")
endforeach()

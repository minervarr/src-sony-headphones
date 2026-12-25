# Essential code only. A consumer adds this folder (or just core/) with add_subdirectory.
# core/ is portable C with no platform include; platform/<os> are the transports.
cmake_minimum_required(VERSION 3.16)
project(sonyHeadphones C)
add_subdirectory(core)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  add_subdirectory(platform/linux)
endif()

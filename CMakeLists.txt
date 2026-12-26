# Essential portable code only. A consumer adds this folder with add_subdirectory.
# Transports live in src_linux_SonyHeadphones, src_android_SonyHeadphones and src_windows_SonyHeadphones.
cmake_minimum_required(VERSION 3.16)
project(sonyHeadphones C)
add_subdirectory(core)

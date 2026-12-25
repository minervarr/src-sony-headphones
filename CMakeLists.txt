# Essential portable code only. A consumer adds this folder with add_subdirectory.
# Transports live in src-linux-sony-headphones, src-android-sony-headphones and src-windows-sony-headphones.
cmake_minimum_required(VERSION 3.16)
project(sonyHeadphones C)
add_subdirectory(core)

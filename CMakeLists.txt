# Essential portable Sony headphones protocol code (plain C11, no OS calls, no allocation by the library).
# A consumer adds this folder with add_subdirectory and links the target sonyCore.
# Transports (RFCOMM/Bluetooth sockets) are NOT here: see the recipes in doc_SonyHeadphones.
cmake_minimum_required(VERSION 3.16)
project(sonyCore C)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
add_library(sonyCore STATIC src/sony_frame.c src/sony_session.c src/sony_messages.c src/sony_link.c src/sony_connect.c src/sony_functionTable.c src/sony_payload.c src/sony_payloadTable.c src/sony_v1.c)
target_include_directories(sonyCore PUBLIC include)
target_compile_options(sonyCore PRIVATE -Wall -Wextra -Wpedantic -Werror -fno-stack-protector)

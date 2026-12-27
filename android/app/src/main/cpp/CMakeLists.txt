cmake_minimum_required(VERSION 3.22.1)
project(peach_android C CXX)

set(CORE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../../../../switch/src")

add_library(peach_android SHARED
    native_bridge.cpp
    "${CORE_DIR}/peach_core.cpp"
    "${CORE_DIR}/z80.c"
)

target_include_directories(peach_android PRIVATE "${CORE_DIR}")
target_compile_options(peach_android PRIVATE -O2 -Wno-unused-function -Wno-unused-variable)
target_link_libraries(peach_android log m)

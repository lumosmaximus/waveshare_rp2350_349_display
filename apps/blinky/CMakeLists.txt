cmake_minimum_required(VERSION 3.20.0)

# Make west find our out-of-tree board dir (../../boards/waveshare/...)
list(APPEND BOARD_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../..)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(blinky_rp2350_349)

target_sources(app PRIVATE src/main.c)

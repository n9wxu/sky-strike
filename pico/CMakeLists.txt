# SKY STRIKE for the Raspberry Pi Pico + Waveshare Pico-LCD-1.14 (sound: PWM on GP26 into an LM386).
#   PICO_SDK_PATH=~/pico-sdk cmake -S pico -B build/pico && cmake --build build/pico
#   picotool load -f -x build/pico/sky_strike.uf2
cmake_minimum_required(VERSION 3.13)
set(PICO_BOARD pico CACHE STRING "Board type")
include(pico_sdk_import.cmake)
project(sky_strike C CXX ASM)
set(CMAKE_C_STANDARD 11)
pico_sdk_init()

set(SRC ${CMAKE_CURRENT_SOURCE_DIR}/../src)
file(GLOB GAME_SRC CONFIGURE_DEPENDS ${SRC}/sky/*.c)
add_executable(sky_strike main_pico.c audio.c nosound.c ${SRC}/gfx.c ${SRC}/art_atlas.c ${SRC}/canvas_none.c ${GAME_SRC})
target_include_directories(sky_strike PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${SRC})
target_compile_options(sky_strike PRIVATE -Wall -O2)
target_link_libraries(sky_strike pico_stdlib pico_multicore hardware_spi hardware_dma hardware_pwm)
pico_enable_stdio_usb(sky_strike 1)
pico_enable_stdio_uart(sky_strike 0)
pico_add_extra_outputs(sky_strike)

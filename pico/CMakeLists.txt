cmake_minimum_required(VERSION 3.13)

# Target board: Raspberry Pi Pico 2 (RP2350).
set(PICO_BOARD pico2 CACHE STRING "Target board")

# Pulls in the pico-sdk from PICO_SDK_PATH.
include(pico_sdk_import.cmake)

project(fractal_pico C CXX ASM)
set(CMAKE_C_STANDARD 11)

pico_sdk_init()

add_executable(fractal_pico
    main.c
    lcd.c
    ../src/fractal.c   # same computation core as the simulator
    ../src/overlay.c   # crosshair and value of c
)

target_include_directories(fractal_pico PRIVATE ../src)
target_compile_options(fractal_pico PRIVATE -Wall -Wextra)
target_link_libraries(fractal_pico pico_stdlib pico_multicore hardware_spi)

# printf over USB instead of the UART pins.
pico_enable_stdio_usb(fractal_pico 1)
pico_enable_stdio_uart(fractal_pico 0)

# Also produce the .uf2 file to flash.
pico_add_extra_outputs(fractal_pico)

# --- Benchmark: timings on the Pico (make pico-bench) ---
add_executable(fractal_bench
    bench.c
    ../src/fractal.c
)
target_include_directories(fractal_bench PRIVATE ../src)
target_compile_options(fractal_bench PRIVATE -Wall -Wextra)
target_link_libraries(fractal_bench pico_stdlib)
pico_enable_stdio_usb(fractal_bench 1)
pico_enable_stdio_uart(fractal_bench 0)
pico_add_extra_outputs(fractal_bench)

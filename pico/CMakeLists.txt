cmake_minimum_required(VERSION 3.13)

# La scheda: Raspberry Pi Pico 2 (chip RP2350, core Arm).
set(PICO_BOARD pico2 CACHE STRING "Scheda di destinazione")

# Aggancia il pico-sdk: legge la variabile PICO_SDK_PATH.
include(pico_sdk_import.cmake)

project(fractal_pico C CXX ASM)
set(CMAKE_C_STANDARD 11)

pico_sdk_init()

add_executable(fractal_pico
    main.c
    lcd.c
    ../src/fractal.c   # lo stesso nucleo di calcolo del simulatore
    ../src/overlay.c   # mirino e costante sopra l'immagine
)

target_include_directories(fractal_pico PRIVATE ../src)
target_compile_options(fractal_pico PRIVATE -Wall -Wextra)
target_link_libraries(fractal_pico pico_stdlib pico_multicore hardware_spi)

# printf sulla porta USB invece che sui pin della seriale.
pico_enable_stdio_usb(fractal_pico 1)
pico_enable_stdio_uart(fractal_pico 0)

# Produce anche il file .uf2, quello che si carica sulla scheda.
pico_add_extra_outputs(fractal_pico)

# --- Banco di prova: misura i tempi di calcolo sul Pico (make pico-bench) ---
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

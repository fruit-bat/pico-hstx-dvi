cmake_minimum_required(VERSION 3.12)

# HSTX is only on the RP2350, so build for a Pico 2 unless told otherwise,
# e.g. cmake -DPICO_BOARD=pico2_w ..
if (NOT DEFINED PICO_BOARD AND NOT DEFINED ENV{PICO_BOARD})
    set(PICO_BOARD pico2)
endif()

# Pull in PICO SDK (must be before project)
include(pico_sdk_import.cmake)

# We also need PICO EXTRAS
include(pico_extras_import.cmake)

project(pico_hstx_dvi C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

if (PICO_SDK_VERSION_STRING VERSION_LESS "2.0.0")
    message(FATAL_ERROR "Raspberry Pi Pico SDK version 2.0.0 (or later) required. Current version is ${PICO_SDK_VERSION_STRING}")
endif()

pico_sdk_init()

if (PICO_PLATFORM STREQUAL "rp2040")
    message(FATAL_ERROR "HSTX needs an RP2350 board, but PICO_BOARD '${PICO_BOARD}' is an RP2040")
endif()

add_compile_options(-Wall)

# Helpers shared by the apps
include_directories(${CMAKE_CURRENT_LIST_DIR}/common)

get_filename_component(PICO_FOLDER ${CMAKE_CURRENT_LIST_DIR}/../.. ABSOLUTE)

add_subdirectory(${PICO_FOLDER}/pico-hstx-dvi "${CMAKE_CURRENT_BINARY_DIR}/pico-hstx-dvi")

# SD card & FAT file system
include(${PICO_FOLDER}/pimoroni-pico/drivers/fatfs/fatfs.cmake)
include(${PICO_FOLDER}/pimoroni-pico/drivers/sdcard/sdcard.cmake)

# Buttons on GPIOs for the games, each to ground, as well as the pads, e.g.
# cmake -DGAME_BUTTONS=ON .. Off, the GPIOs are left free for other things.
option(GAME_BUTTONS "Read buttons on GPIOs in the games" OFF)

# NES or SNES gamepads for the games, using pico-nespad, e.g. cmake -DGAME_NESPAD=OFF ..
option(GAME_NESPAD "Read NES or SNES gamepads in the games, using pico-nespad" ON)
if (GAME_NESPAD)
  add_subdirectory(${PICO_FOLDER}/pico-nespad "${CMAKE_CURRENT_BINARY_DIR}/pico-nespad")
endif()

# A PS/2 keyboard for the games, on GPIOs 0 and 1, e.g. cmake -DGAME_PS2KBD=ON ..
# Not yet working on hardware, so off for now
option(GAME_PS2KBD "Read a PS/2 keyboard in the games, using pico-ps2-keyboard" OFF)
# Prints what goes to and from the keyboard, over USB serial
option(GAME_PS2KBD_DEBUG "Print the PS/2 keyboard's traffic" OFF)
if (GAME_PS2KBD)
  add_subdirectory(${PICO_FOLDER}/pico-ps2-keyboard "${CMAKE_CURRENT_BINARY_DIR}/pico-ps2-keyboard")
endif()

# A USB keyboard for the games, on the Pico's USB port as a host, using tinyusb
# and pico-hid-host, e.g. cmake -DGAME_USBKBD=ON .. The port can't then be the
# serial port, so stdio goes to the UART on GPIOs 0 and 1 instead.
option(GAME_USBKBD "Read a USB keyboard in the games, using pico-hid-host" OFF)
if (GAME_USBKBD)
  add_subdirectory(${PICO_FOLDER}/pico-hid-host "${CMAKE_CURRENT_BINARY_DIR}/pico-hid-host")
endif()

# Music and sounds for the games, as MIDI to a General MIDI synth such as a
# SAM2695 or a VS1053b, on UART1's TX, GPIO 8, which is then no button's
option(GAME_MIDI "Play the games' music and sounds on a MIDI synth on GPIO 8" ON)

add_subdirectory(common/game "${CMAKE_CURRENT_BINARY_DIR}/game_common")

add_subdirectory(hstx_dvi_hello_world  "${CMAKE_CURRENT_BINARY_DIR}/hstx_dvi_hello_world")
add_subdirectory(hstx_dvi_row_fifo_test  "${CMAKE_CURRENT_BINARY_DIR}/hstx_dvi_row_fifo_test")
add_subdirectory(hstx_dvi_text_test  "${CMAKE_CURRENT_BINARY_DIR}/hstx_dvi_text_test")
add_subdirectory(hstx_dvi_tmt_test  "${CMAKE_CURRENT_BINARY_DIR}/hstx_dvi_tmt_test")
add_subdirectory(hstx_dvi_vt_test  "${CMAKE_CURRENT_BINARY_DIR}/hstx_dvi_vt_test")
add_subdirectory(hstx_dvi_sprite_test  "${CMAKE_CURRENT_BINARY_DIR}/hstx_dvi_sprite_test")
add_subdirectory(hstx_dvi_defender  "${CMAKE_CURRENT_BINARY_DIR}/hstx_dvi_defender")
add_subdirectory(hstx_dvi_riftrunner  "${CMAKE_CURRENT_BINARY_DIR}/hstx_dvi_riftrunner")
add_subdirectory(hstx_dvi_christmas  "${CMAKE_CURRENT_BINARY_DIR}/hstx_dvi_christmas")
add_subdirectory(hstx_dvi_wildwood  "${CMAKE_CURRENT_BINARY_DIR}/hstx_dvi_wildwood")
add_subdirectory(hstx_dvi_manor  "${CMAKE_CURRENT_BINARY_DIR}/hstx_dvi_manor")
add_subdirectory(hstx_dvi_lisp_test  "${CMAKE_CURRENT_BINARY_DIR}/hstx_dvi_lisp_test")
add_subdirectory(hstx_dvi_cpm  "${CMAKE_CURRENT_BINARY_DIR}/hstx_dvi_cpm")
add_subdirectory(hstx_dvi_android_test  "${CMAKE_CURRENT_BINARY_DIR}/hstx_dvi_android_test")
add_subdirectory(hstx_dvi_wireframe_test  "${CMAKE_CURRENT_BINARY_DIR}/hstx_dvi_wireframe_test")
add_subdirectory(hstx_dvi_harmless  "${CMAKE_CURRENT_BINARY_DIR}/hstx_dvi_harmless")

# The games' serial port, moved off the USB port when it is a keyboard's host
if (GAME_USBKBD)
  foreach(game hstx_dvi_sprite_test hstx_dvi_defender hstx_dvi_riftrunner hstx_dvi_christmas hstx_dvi_wildwood hstx_dvi_manor
      hstx_dvi_android_test hstx_dvi_wireframe_test hstx_dvi_harmless hstx_dvi_cpm)
    pico_enable_stdio_usb(${game} 0)
    pico_enable_stdio_uart(${game} 1)
  endforeach()
endif()

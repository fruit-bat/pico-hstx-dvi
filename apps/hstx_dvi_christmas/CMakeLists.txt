add_executable(hstx_dvi_christmas
  ${CMAKE_CURRENT_LIST_DIR}/src/main.c
  ${CMAKE_CURRENT_LIST_DIR}/src/xm_art.c
  ${CMAKE_CURRENT_LIST_DIR}/src/xm_scene.c
  ${CMAKE_CURRENT_LIST_DIR}/src/xm_snow.c
  ${CMAKE_CURRENT_LIST_DIR}/src/xm_canvas.c
  ${CMAKE_CURRENT_LIST_DIR}/src/xm_deer.c
  ${CMAKE_CURRENT_LIST_DIR}/src/xm_sleigh.c
  ${CMAKE_CURRENT_LIST_DIR}/src/xm_sound.c
  ${CMAKE_CURRENT_LIST_DIR}/src/xm_sound_data.c
)

target_compile_definitions(hstx_dvi_christmas PRIVATE
  PICO_CORE1_STACK_SIZE=0x400
  MODE_BYTES_PER_PIXEL=1
  # Buttons, if built with GAME_BUTTONS, on GPIOs 2 to 7, clear of the MIDI
  # synth on 8
  XM_INP_GPIO_START=2
  # Prints how far ahead of the display the renderer keeps, each second
  HSTX_DVI_SPRITE_TIMING=1
)

target_link_libraries(hstx_dvi_christmas
  pico_stdlib
  pico_multicore
  hardware_dma
  hardware_pio
  pico_sync
  pico_hstx_dvi
  game_common
)

# create map/bin/hex file etc.
pico_add_extra_outputs(hstx_dvi_christmas)

pico_enable_stdio_usb(hstx_dvi_christmas 1)
pico_enable_stdio_uart(hstx_dvi_christmas 0)

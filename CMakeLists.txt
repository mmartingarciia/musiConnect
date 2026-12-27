cmake_minimum_required(VERSION 3.20)

set(BOARD frdm_kl25z)
set(TOOLCHAIN gcc)
if (NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE MinSizeRel)
endif ()

# Toolchain, arranque y soporte de placa de TinyUSB (va antes de project())
include(${CMAKE_CURRENT_LIST_DIR}/lib/tinyusb/hw/bsp/family_support.cmake)

project(musiconnect C CXX ASM)
family_initialize_project(${PROJECT_NAME} ${CMAKE_CURRENT_LIST_DIR})

add_executable(${PROJECT_NAME}
  src/main.cpp
  src/startup.c
  src/audio/internal_adc_source.cpp
  src/audio/tone_source.cpp
  src/test/dac_tone.cpp
  src/usb/usb_descriptors.cpp
  src/usb/usb_microphone.cpp
  ${SDK_DIR}/drivers/adc16/fsl_adc16.c
  )
target_include_directories(${PROJECT_NAME} PUBLIC src ${SDK_DIR}/drivers/adc16)
set_source_files_properties(${SDK_DIR}/drivers/adc16/fsl_adc16.c PROPERTIES COMPILE_OPTIONS -w)
set_target_properties(${PROJECT_NAME} PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
target_compile_options(${PROJECT_NAME} PRIVATE
  $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions -fno-rtti -fno-threadsafe-statics>
  )

family_configure_device_example(${PROJECT_NAME} noos)

# TinyUSB agrega advertencias que solo existen para C y g++ rechaza
get_target_property(warning_options ${PROJECT_NAME} COMPILE_OPTIONS)
list(REMOVE_ITEM warning_options -Wstrict-prototypes -Werror-implicit-function-declaration -Wmissing-prototypes)
set_target_properties(${PROJECT_NAME} PROPERTIES COMPILE_OPTIONS "${warning_options}")

# El arranque de la placa llama a app_start() (src/startup.c) en lugar de ir directo a main()
set_source_files_properties(${STARTUP_FILE_GNU} PROPERTIES COMPILE_DEFINITIONS __START=app_start)

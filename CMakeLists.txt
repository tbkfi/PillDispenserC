cmake_minimum_required(VERSION 3.12)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_BUILD_TYPE Debug)
add_compile_options(-O0 -g)

set(PICO_BOARD pico_w)

# Include build functions from Pico SDK
set(PICO_SDK_PATH "${CMAKE_CURRENT_LIST_DIR}/../pico-sdk")
include(${PICO_SDK_PATH}/external/pico_sdk_import.cmake)

project(pilldispenser C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

pico_sdk_init()

add_compile_options(
	-Wall
	-Wno-format
	-Wno-unused-function
	-Wno-maybe-uninitialized
)
add_executable(
	${PROJECT_NAME} 
	main.c
	statemachine.c
	utility.c
	driver/iuart.c
	driver/i2c.c
)

# Create map/bin/hex/uf2
pico_add_extra_outputs(${PROJECT_NAME})

# Link needed libs
target_link_libraries(${PROJECT_NAME} 
	pico_stdlib
	hardware_gpio
	hardware_uart
	hardware_adc
	hardware_pwm
	hardware_i2c
	pico_multicore
)

# Disable usb output, enable uart output
pico_enable_stdio_usb(${PROJECT_NAME} 0)
pico_enable_stdio_uart(${PROJECT_NAME} 1)


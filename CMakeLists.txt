cmake_minimum_required(VERSION 3.22)

#
# This file is generated only once,
# and is not re-generated if converter is called multiple times.
#
# User is free to modify the file as much as necessary
#

# Setup compiler settings
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

# Enable verbose output from Makefile builds.
set(CMAKE_VERBOSE_MAKEFILE OFF)

# Define the build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

# Set the project name
set(CMAKE_PROJECT_NAME H7_FANKE)

# Include toolchain file
include("Cmake/gcc-arm-none-eabi.cmake")
include("Cmake/stm32h7_hal.cmake")
include("Cmake/middlewares.cmake")

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Core project settings
project(${CMAKE_PROJECT_NAME})
message("Build type: " ${CMAKE_BUILD_TYPE})

# Enable CMake support for ASM and C languages
enable_language(ASM C CXX)

# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME})

# Add some compile commonds
target_compile_options(${CMAKE_PROJECT_NAME} PRIVATE
	-Wno-unused-parameter
	-Wno-pedantic
)

# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined library search paths
)

# Add sources to executable
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user sources here
	startup_stm32h750xx.s
    ${STM32H7_HAL_SRC}
    ${MIDDLEWARES_SRC}
    Drivers/BSP/led/led.c
	Drivers/BSP/usart/uart.c
	Drivers/BSP/sdram/sdram.c
	Drivers/BSP/dcmi/dcmi.c
	Drivers/BSP/sd/sd.c
	Drivers/BSP/sw_i2c/sw_i2c.c
	Drivers/BSP/ov5640/ov5640_r.c
	Drivers/BSP/ltdc/ltdc.c
	Drivers/BSP/lcd/lcd.c
	Drivers/BSP/lcd/lcd_fonts.c
	Drivers/BSP/eth/eth_phy.c
	Drivers/BSP/mmem/mmem.c
	App/Main/Src/main.cpp
	App/Main/Src/board.c
	App/Main/Src/stm32h7xx_hal_msp.c
	App/Main/Src/system_stm32h7xx.c
	App/Main/Src/stm32h7xx_it.c
	App/Main/Src/syscalls.c
	App/Main/Src/sysmem.c
	App/LWIP/ethernetif.c
	App/LWIP/lwip_app.c
)

# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined include paths
    ${STM32H7_HAL_INC}
    ${MIDDLEWARES_INC}
    Drivers/BSP/led/
	Drivers/BSP/usart/
	Drivers/BSP/sdram/
	Drivers/BSP/dcmi/
	Drivers/BSP/sd/
	Drivers/BSP/sw_i2c/
	Drivers/BSP/ov5640/
	Drivers/BSP/ltdc/
	Drivers/BSP/lcd/
	Drivers/BSP/eth/
	Drivers/BSP/mmem/
    App/Main/Inc/
	App/LWIP
	App/FreeRTOS
)

# Add project symbols (macros)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined symbols
	USE_FULL_LL_DRIVER 
	USE_PWR_LDO_SUPPLY 
    USE_HAL_DRIVER 
	STM32H750xx
    $<$<CONFIG:Debug>:DEBUG>
)

# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME}
    # Add user defined libraries
)

# Generate HEX and BIN file
set(HEX_FILE ${PROJECT_BINARY_DIR}/${PROJECT_NAME}.hex)
set(BIN_FILE ${PROJECT_BINARY_DIR}/${PROJECT_NAME}.bin)

add_custom_command(
    TARGET ${PROJECT_NAME}
    POST_BUILD
    COMMAND echo "Building ${HEX_FILE}"
    COMMAND echo "Building ${BIN_FILE}"
    COMMAND ${CMAKE_OBJCOPY} -Oihex   ${PROJECT_NAME}.elf ${HEX_FILE}
    COMMAND ${CMAKE_OBJCOPY} -Obinary ${PROJECT_NAME}.elf ${BIN_FILE}
)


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


# Define the build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

# Set the project name
set(CMAKE_PROJECT_NAME demo)

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Core project settings
project(${CMAKE_PROJECT_NAME})
message("Build type: " ${CMAKE_BUILD_TYPE})

# Enable CMake support for ASM and C languages
enable_language(C ASM)

# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME})

# Add STM32CubeMX generated sources
add_subdirectory(cmake/stm32cubemx)

# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined library search paths
)

# Add sources to executable
# NOTE: 以下为用户代码，按 MDK-ARM\demo.uvprojx 里的 APP / Component 分组补齐。
#       原来这里是空的 —— CubeMX 只生成 Core/ 与 Drivers/，用户自己加的 APP/、Component/
#       不会被写进 CMakeLists，会导致链接期报 undefined reference
#       （main.c 调用的 scheduler_*/adc_tim_dma_init/dac_sin_init/rt_ringbuffer_init
#        以及 HAL 回调 HAL_UARTEx_RxEventCallback / HAL_ADC_ConvCpltCallback 都在这些文件里）。
#       Component/oled 未加入：Keil 工程里也没有编译它，保持一致。
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/APP/adc_app.c
    ${CMAKE_CURRENT_SOURCE_DIR}/APP/key_app.c
    ${CMAKE_CURRENT_SOURCE_DIR}/APP/led_app.c
    ${CMAKE_CURRENT_SOURCE_DIR}/APP/scheduler.c
    ${CMAKE_CURRENT_SOURCE_DIR}/APP/uart_app.c
    ${CMAKE_CURRENT_SOURCE_DIR}/APP/modbus_crc.c
    ${CMAKE_CURRENT_SOURCE_DIR}/APP/modbus_regs.c  
    ${CMAKE_CURRENT_SOURCE_DIR}/APP/modbus_slave.c      
    ${CMAKE_CURRENT_SOURCE_DIR}/Component/ringbuffer/ringbuffer.c
)

# Add include paths
# NOTE: 对应 Keil 的 IncludePath（../APP;../Component/ringbuffer）
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/APP
    ${CMAKE_CURRENT_SOURCE_DIR}/Component/ringbuffer
)

# Add project symbols (macros)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined symbols
)

# Remove wrong libob.a library dependency when using cpp files
list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME}
    stm32cubemx

    # Add user defined libraries
)

# newlib-nano 默认不带浮点 printf。
# APP/uart_app.c 的 my_printf() 用 vsnprintf 打印 "%.2f"（adc_app.c 里打印电压），
# 不加这一项会打印不出小数部分（行为与 Keil 下不一致），但没有编译错误、很容易漏。
target_link_options(${CMAKE_PROJECT_NAME} PRIVATE -u _printf_float)
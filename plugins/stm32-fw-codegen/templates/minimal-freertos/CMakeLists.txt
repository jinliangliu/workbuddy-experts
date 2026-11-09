# minimal-freertos / CMakeLists.txt
#
# EVIDENCE LEVEL: E1 (static review). NOT compiled in this package.
# Vendor sources (STM32G0 HAL/CMSIS + FreeRTOS-Kernel) are NOT bundled.
# Supply them via the variables below; the build fails loudly if missing.
#
#   cmake -B build -G Ninja \
#     -DCMAKE_TOOLCHAIN_FILE=toolchain.cmake \
#     -DSTM32CUBEG0_DIR=<path-to-STM32CubeG0> \
#     -DFREERTOS_KERNEL_DIR=<path-to-FreeRTOS-Kernel>
#   cmake --build build

cmake_minimum_required(VERSION 3.20)
project(minimal_freertos C ASM)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(NOT DEFINED STM32CUBEG0_DIR OR NOT DEFINED FREERTOS_KERNEL_DIR)
    message(FATAL_ERROR
        "Set STM32CUBEG0_DIR and FREERTOS_KERNEL_DIR. "
        "Vendor source is deliberately not bundled and is read-only.")
endif()

set(MCU_FLAGS
    -mcpu=cortex-m0plus
    -mthumb
    -mfloat-abi=soft
    -fno-builtin
    -ffunction-sections
    -fdata-sections
    -Wall -Wextra
)

add_executable(${PROJECT_NAME}.elf
    main.c
    # ---- vendor, read-only: never patch these in place ----
    ${STM32CUBEG0_DIR}/Drivers/CMSIS/Device/ST/STM32G0xx/Source/Templates/gcc/startup_stm32g0b1xx.s
    ${STM32CUBEG0_DIR}/Drivers/CMSIS/Device/ST/STM32G0xx/Source/Templates/system_stm32g0xx.c
    ${STM32CUBEG0_DIR}/Drivers/STM32G0xx_HAL_Driver/Src/stm32g0xx_hal.c
    ${STM32CUBEG0_DIR}/Drivers/STM32G0xx_HAL_Driver/Src/stm32g0xx_hal_rcc.c
    ${STM32CUBEG0_DIR}/Drivers/STM32G0xx_HAL_Driver/Src/stm32g0xx_hal_rcc_ex.c
    ${STM32CUBEG0_DIR}/Drivers/STM32G0xx_HAL_Driver/Src/stm32g0xx_hal_gpio.c
    ${STM32CUBEG0_DIR}/Drivers/STM32G0xx_HAL_Driver/Src/stm32g0xx_hal_uart.c
    ${STM32CUBEG0_DIR}/Drivers/STM32G0xx_HAL_Driver/Src/stm32g0xx_hal_cortex.c
    ${FREERTOS_KERNEL_DIR}/tasks.c
    ${FREERTOS_KERNEL_DIR}/queue.c
    ${FREERTOS_KERNEL_DIR}/list.c
    ${FREERTOS_KERNEL_DIR}/timers.c
    ${FREERTOS_KERNEL_DIR}/portable/GCC/ARM_CM0/port.c
    ${FREERTOS_KERNEL_DIR}/portable/MemMang/heap_1.c
)

target_include_directories(${PROJECT_NAME}.elf PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${STM32CUBEG0_DIR}/Drivers/CMSIS/Device/ST/STM32G0xx/Include
    ${STM32CUBEG0_DIR}/Drivers/CMSIS/Include
    ${STM32CUBEG0_DIR}/Drivers/STM32G0xx_HAL_Driver/Inc
    ${FREERTOS_KERNEL_DIR}/include
    ${FREERTOS_KERNEL_DIR}/portable/GCC/ARM_CM0
)

target_compile_definitions(${PROJECT_NAME}.elf PRIVATE
    STM32G0B1xx
    USE_HAL_DRIVER
    HSE_VALUE=8000000
)

target_compile_options(${PROJECT_NAME}.elf PRIVATE ${MCU_FLAGS})
target_link_options(${PROJECT_NAME}.elf PRIVATE
    ${MCU_FLAGS}
    -T${CMAKE_CURRENT_SOURCE_DIR}/../linker/STM32G0B1RE_FLASH.ld
    -Wl,--gc-sections
    -Wl,-Map=${PROJECT_NAME}.map
    --specs=nano.specs
    --specs=nosys.specs
)

# Linker script is board-specific and NOT bundled. Fail early, with a reason.
if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/../linker/STM32G0B1RE_FLASH.ld)
    message(FATAL_ERROR "Missing linker script: supply STM32G0B1RE_FLASH.ld (512K FLASH / 144K RAM).")
endif()

cmake_minimum_required(VERSION 3.20)
project(stm32_usart2_cli LANGUAGES C CXX ASM)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Useful for clangd / VS Code IntelliSense on both host and target
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Host-testable libraries (always built; zero hardware dependencies)
add_subdirectory(libs/core)
add_subdirectory(libs/app)

if(CMAKE_CROSSCOMPILING)
    # --- STM32F446RE Firmware Build ---
    add_subdirectory(libs/drivers)

    set(CPU_FLAGS -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard)
    set(LINKER_SCRIPT "${CMAKE_SOURCE_DIR}/platform/stm32f446re.ld")

    add_executable(${PROJECT_NAME}.elf
        src/main.cpp
        platform/startup_stm32f446retx.s
        platform/fault_handler.cpp
    )

    target_link_libraries(${PROJECT_NAME}.elf PRIVATE 
        app drivers core
    )

    target_compile_options(${PROJECT_NAME}.elf PRIVATE
        ${CPU_FLAGS}
        -Wall -Wextra -O2 -g3
        -ffunction-sections -fdata-sections
        $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions -fno-rtti -fno-threadsafe-statics>
        $<$<COMPILE_LANGUAGE:ASM>:-x assembler-with-cpp>
    )

    target_link_options(${PROJECT_NAME}.elf PRIVATE
        ${CPU_FLAGS}
        -T${LINKER_SCRIPT}
        -nostartfiles
        --specs=nano.specs
        --specs=nosys.specs
        -Wl,--gc-sections
        -Wl,-Map=${PROJECT_NAME}.map
    )

    # Print Flash/RAM usage and generate .hex / .bin for flashing
    add_custom_command(TARGET ${PROJECT_NAME}.elf POST_BUILD
        COMMAND ${CMAKE_SIZE} $<TARGET_FILE:${PROJECT_NAME}.elf>
        COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:${PROJECT_NAME}.elf> ${PROJECT_NAME}.hex
        COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${PROJECT_NAME}.elf> ${PROJECT_NAME}.bin
    )

else()
    # --- Host Unit Test Build (No Board Needed) ---
    enable_testing()
    add_subdirectory(tests)
endif()
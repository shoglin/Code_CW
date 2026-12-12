# Standalone ARM GCC build using HAL/CMSIS and *.ld/*.s supplied by CubeMX.
# Generate into cube/ (separate folder) to keep THIS CMakeLists.txt intact.
set(CUBE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/cube" CACHE PATH "CubeMX generated project directory")
set(CORE_SRC "${CUBE_DIR}/Core/Src")
set(CORE_INC "${CUBE_DIR}/Core/Inc")
set(HAL_DIR "${CUBE_DIR}/Drivers/STM32F4xx_HAL_Driver")
set(CMSIS_DIR "${CUBE_DIR}/Drivers/CMSIS")
if(NOT EXISTS "${HAL_DIR}/Inc/stm32f4xx_hal.h" OR NOT EXISTS "${CORE_SRC}/main.c")
    message(FATAL_ERROR "CubeMX-generated Core and Drivers not found under ${CUBE_DIR}.\n"
        "Generate a STM32F407VGT6 HAL project into the cube/ folder first.\n"
        "See README.md /docs/cubemx_checklist.md")
endif()
file(GLOB STARTUP_LIST
    "${CUBE_DIR}/Core/Startup/startup_stm32f407*.s"
    "${CUBE_DIR}/Core/Startup/startup_stm32f407*.S"
    "${CUBE_DIR}/startup_stm32f407*.s"
    "${CUBE_DIR}/startup_stm32f407*.S")
file(GLOB LINKER_LIST "${CUBE_DIR}/*FLASH.ld")
list(LENGTH STARTUP_LIST NST)
list(LENGTH LINKER_LIST NLD)
if(NST EQUAL 0 OR NLD EQUAL 0)
    message(FATAL_ERROR "Missing startup_stm32f407*.s and/or *FLASH.ld in ${CUBE_DIR}")
endif()
list(GET STARTUP_LIST 0 STARTUP_FILE)
list(GET LINKER_LIST 0 LINKER_FILE)
set(GEN_SOURCES)
foreach(name main gpio adc dma usart tim iwdg stm32f4xx_it stm32f4xx_hal_msp system_stm32f4xx)
    if(EXISTS "${CORE_SRC}/${name}.c")
        list(APPEND GEN_SOURCES "${CORE_SRC}/${name}.c")
    endif()
endforeach()
set(HAL_SOURCES)
foreach(name hal hal_cortex hal_rcc hal_rcc_ex hal_gpio hal_dma hal_dma_ex
             hal_adc hal_adc_ex hal_uart hal_tim hal_tim_ex hal_flash hal_flash_ex
             hal_pwr hal_pwr_ex hal_iwdg)
    set(f "${HAL_DIR}/Src/stm32f4xx_${name}.c")
    if(EXISTS "${f}")
        list(APPEND HAL_SOURCES "${f}")
    endif()
endforeach()
add_executable(manipulator.elf
    ${GEN_SOURCES} ${HAL_SOURCES} ${STARTUP_FILE} platform/stm32/board_stm32.c)
target_include_directories(manipulator.elf PRIVATE
    include "${CORE_INC}" "${HAL_DIR}/Inc" "${CMSIS_DIR}/Include"
    "${CMSIS_DIR}/Device/ST/STM32F4xx/Include")
target_compile_definitions(manipulator.elf PRIVATE USE_HAL_DRIVER STM32F407xx)
target_compile_options(manipulator.elf PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(manipulator.elf PRIVATE manipulator_app m)
target_link_options(manipulator.elf PRIVATE "-T${LINKER_FILE}"
    "-Wl,-Map=${CMAKE_BINARY_DIR}/manipulator.map" -Wl,--gc-sections
    -Wl,--print-memory-usage --specs=nano.specs --specs=nosys.specs)
add_custom_command(TARGET manipulator.elf POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:manipulator.elf> "${CMAKE_BINARY_DIR}/manipulator.hex"
    COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:manipulator.elf> "${CMAKE_BINARY_DIR}/manipulator.bin"
    COMMENT "Generating HEX and BIN")

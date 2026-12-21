cmake_minimum_required(VERSION 3.21)

set(PROJECT "PicoStation1")

# FIXME: This week YOU MUST MODIFY this file by appending some lines at the end.

if (PICO_SDK_PATH)
    message("PICO_SDK_PATH already set to ${PICO_SDK_PATH}")
elseif (DEFINED ENV{PICO_SDK_PATH})
    set(PICO_SDK_PATH $ENV{PICO_SDK_PATH})
    message("PICO_SDK_PATH found in ENV and set to ${PICO_SDK_PATH}")
else()
    message("PICO_SDK_PATH not set, looking for alternative paths")
    if (EXISTS $ENV{HOME}/Pico/pico-sdk)
        set(PICO_SDK_PATH $ENV{HOME}/Pico/pico-sdk)
    elseif(EXISTS $ENV{HOME}/pico/pico-sdk)
        set(PICO_SDK_PATH $ENV{HOME}/pico/pico-sdk)
    elseif (EXISTS $ENV{HOME}/pico-sdk)
        set(PICO_SDK_PATH $ENV{HOME}/pico-sdk)
    else()
        message(FATAL_ERROR "PICO_SDK_PATH not set and SDK not found in default locations")
    endif()
    message("PICO_SDK_PATH set to ${PICO_SDK_PATH}")
endif()

set(PICO_BOARD pico2_w CACHE STRING "Board type")
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(PICO_SDK_FETCH_FROM_GIT off)
include(pico_sdk_import.cmake)

project(${PROJECT})

pico_sdk_init()

add_subdirectory(libs/pico_fatfs)

add_executable(
        ${PROJECT}
        buttons.h
        engine.h
        engine_internal.h
        engine_types.h
        api.h
)

target_link_libraries(
        ${PROJECT}
        pico_stdlib
        hardware_pwm
        hardware_adc
        pico_rand
        pico_fatfs
)

target_compile_options(${PROJECT} PRIVATE -Wall -Wno-format -Wno-unused-function -Wno-maybe-uninitialized)
target_compile_features(${PROJECT} PRIVATE cxx_std_23 c_std_17)

pico_add_extra_outputs(${PROJECT})

pico_enable_stdio_usb(${PROJECT} 1)
pico_enable_stdio_uart(${PROJECT} 0)

if (PICO_CYW43_SUPPORTED)
    add_compile_definitions(WIFI)
    target_link_libraries(${PROJECT} pico_cyw43_arch_none)
endif ()
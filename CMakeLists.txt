# Adapted from the CardputerZero Template (MIT).
# SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
# SPDX-FileCopyrightText: 2026 Greg Weir
# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.22)
# CMake project VERSION is numeric. The Debian revision is tracked separately.
project(hamexamcanzero VERSION 1.0.0 LANGUAGES C CXX ASM)
set(APP_PACKAGE_REVISION 1)
set(APP_VERSION "${PROJECT_VERSION}-${APP_PACKAGE_REVISION}")

option(USE_DESKTOP "Build the SDL2 desktop preview" ON)
set(APP_FRAMEBUFFER_DEVICE "/dev/fb0" CACHE STRING "Linux framebuffer")
set(APP_KEY_INPUT_DEVICE "" CACHE STRING "Optional Linux evdev keyboard path")
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
find_package(Python3 REQUIRED COMPONENTS Interpreter)

include(FetchContent)
set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_USE_THORVG_INTERNAL OFF CACHE BOOL "" FORCE)
set(LV_BUILD_CONF_PATH "${PROJECT_SOURCE_DIR}/src/lv_conf.h" CACHE PATH "" FORCE)
FetchContent_Declare(lvgl
    GIT_REPOSITORY https://github.com/lvgl/lvgl.git
    GIT_TAG v9.5.0
    GIT_SHALLOW TRUE)
set(JSON_BuildTests OFF CACHE INTERNAL "")
set(JSON_Install OFF CACHE INTERNAL "")
FetchContent_Declare(nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.12.0
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(lvgl nlohmann_json)
set_property(DIRECTORY "${lvgl_SOURCE_DIR}" PROPERTY EXCLUDE_FROM_ALL TRUE)

target_compile_definitions(lvgl PUBLIC HECZ_DESKTOP=$<BOOL:${USE_DESKTOP}>)
if(USE_DESKTOP)
    find_package(SDL2 CONFIG REQUIRED)
    target_link_libraries(lvgl PUBLIC SDL2::SDL2)
endif()

set(BANK_DIR "${CMAKE_CURRENT_BINARY_DIR}/data")
set(BANK_FILES)
foreach(bank basic_en basic_fr advanced_en advanced_fr)
    list(APPEND BANK_FILES "${BANK_DIR}/${bank}.json.gz")
endforeach()
add_custom_command(OUTPUT ${BANK_FILES}
    COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/scripts/convert_banks.py" --output "${BANK_DIR}"
    DEPENDS scripts/convert_banks.py
            data/raw/basic/amat_basic_quest_delim.txt
            data/raw/advanced/amat_adv_quest_delim.txt
    VERBATIM)
add_custom_target(data DEPENDS ${BANK_FILES})
configure_file(src/banks.S.in generated/banks.S @ONLY)
set_property(SOURCE "${CMAKE_CURRENT_BINARY_DIR}/generated/banks.S"
    PROPERTY OBJECT_DEPENDS ${BANK_FILES})

add_library(exam_core STATIC src/exam.cpp src/storage.cpp "${CMAKE_CURRENT_BINARY_DIR}/generated/banks.S")
add_dependencies(exam_core data)
target_include_directories(exam_core PUBLIC src)
target_link_libraries(exam_core PRIVATE nlohmann_json::nlohmann_json lvgl)
target_compile_definitions(exam_core PRIVATE LODEPNG_NO_COMPILE_CPP)
target_compile_options(exam_core PRIVATE -Wall -Wextra -Wpedantic)

include(CTest)
if(BUILD_TESTING AND USE_DESKTOP)
    add_executable(core_test tests/core.cpp)
    target_link_libraries(core_test PRIVATE exam_core)
    add_test(NAME core COMMAND core_test)
    add_test(NAME converter COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/test_converter.py")
endif()

set(EXAM_FONT "${PROJECT_SOURCE_DIR}/assets/fonts/DejaVuSans-Exam.ttf")
configure_file(src/fonts.S.in generated/fonts.S @ONLY)
set_property(SOURCE "${CMAKE_CURRENT_BINARY_DIR}/generated/fonts.S" PROPERTY OBJECT_DEPENDS "${EXAM_FONT}")

add_library(exam_view STATIC src/app.cpp "${CMAKE_CURRENT_BINARY_DIR}/generated/fonts.S")
target_link_libraries(exam_view PUBLIC exam_core lvgl)
target_compile_definitions(exam_view PRIVATE HECZ_VERSION="${APP_VERSION}")
add_executable(hamexamcanzero src/main.cpp src/keyboard.cpp)
target_link_libraries(hamexamcanzero PRIVATE exam_view)
target_compile_definitions(hamexamcanzero PRIVATE
    APP_FRAMEBUFFER_DEVICE="${APP_FRAMEBUFFER_DEVICE}"
    APP_KEY_INPUT_DEVICE="${APP_KEY_INPUT_DEVICE}")
foreach(target exam_view hamexamcanzero)
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
endforeach()

if(BUILD_TESTING AND USE_DESKTOP)
    add_executable(preview_test tests/preview.cpp src/keyboard.cpp)
    target_link_libraries(preview_test PRIVATE exam_view)
    add_test(NAME preview COMMAND preview_test)
    set_tests_properties(preview PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy")
endif()

if(NOT USE_DESKTOP)
    include(cmake/cm0-package.cmake)
endif()

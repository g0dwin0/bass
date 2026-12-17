cmake_minimum_required(VERSION 3.28)
project(bass C CXX)
set(CMAKE_CXX_STANDARD 23)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
file(GLOB_RECURSE CORE_SOURCES CONFIGURE_DEPENDS src/core/*.cpp)
add_library(bass-core STATIC ${CORE_SOURCES})
target_include_directories(bass-core PUBLIC include include/core lib)
add_executable(bass src/main.cpp src/frontend/window.cpp)
add_library(bass-options INTERFACE)

add_custom_target(bass-version
        ${CMAKE_COMMAND} -D SRC=${CMAKE_SOURCE_DIR}/include/core/version.h.in
        -D DST=${CMAKE_CURRENT_BINARY_DIR}/generated/core/version.h
        -P ${CMAKE_SOURCE_DIR}/GenerateVersion.cmake
)

add_dependencies(${PROJECT_NAME} bass-version)
target_include_directories(${PROJECT_NAME} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_23)

if (UNIX)
    target_compile_options(bass-options INTERFACE
            -g -std=c++23 -Werror -Wextra -Wall -Wconversion
            -fconstexpr-depth=999999999 -Wno-sign-conversion -Wno-float-conversion
    )
    if (CMAKE_CXX_COMPILER_ID MATCHES "^(AppleClang|Clang)$")
        target_compile_options(bass-options INTERFACE
                -Wno-implicit-int-conversion -Wno-implicit-int-float-conversion
                -Wno-shorten-64-to-32
        )
    endif ()
    if (NOT APPLE)
        target_link_options(${PROJECT_NAME} PRIVATE -rdynamic)
    endif ()
elseif (MINGW)
    target_compile_options(bass-options INTERFACE -mno-ms-bitfields)
    target_link_options(bass-options INTERFACE -static -Wl,--stack,16777216)
elseif (MSVC)
    target_compile_options(bass-options INTERFACE /utf-8)
endif ()



if (NOT SDL3_FOUND)
    include(FetchContent)
    set(SDL_STATIC ON CACHE BOOL "Build SDL static library")
    if (MINGW)
        set(SDL_SHARED OFF CACHE BOOL "Build SDL shared library")
        set(SDL_HIDAPI_LIBUSB OFF CACHE BOOL "Use libusb for SDL joysticks")
    endif()
    FetchContent_Declare(
            SDL
            URL https://codeload.github.com/libsdl-org/SDL/tar.gz/b3280307b6e1feaf0a0759c9c9e963dc795fb2eb
            URL_HASH SHA256=6eeadf1fba1a8e7ed36f38057674ac0426492c4003ba9d361ee9c09d936260c7
    )
    message(STATUS "Fetching SDL3 (FetchContent)")
    FetchContent_MakeAvailable(SDL)
    set_property(DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/_deps/sdl-src" PROPERTY EXCLUDE_FROM_ALL TRUE)
endif ()


include(FetchContent)

FetchContent_Declare(
        imgui
        URL https://codeload.github.com/ocornut/imgui/tar.gz/a8b2df20604bc8a7cac4887d3c6b75e72c4742db
        URL_HASH SHA256=2cb5360af3425978f2e5d90a99ddbf2c55cdff36efb8d07e1c194316669aa506
)
message(STATUS "Fetching ImGui (FetchContent)")

FetchContent_GetProperties(imgui)
if (NOT imgui_POPULATED)
    FetchContent_MakeAvailable(imgui)


    add_library(imgui STATIC
            ${imgui_SOURCE_DIR}/imgui.cpp
            ${imgui_SOURCE_DIR}/imgui_draw.cpp
            ${imgui_SOURCE_DIR}/imgui_widgets.cpp
            ${imgui_SOURCE_DIR}/imgui_tables.cpp
            ${imgui_SOURCE_DIR}/imgui_demo.cpp
            ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp
            ${imgui_SOURCE_DIR}/backends/imgui_impl_sdlrenderer3.cpp
    )

    target_include_directories(imgui PUBLIC
            ${imgui_SOURCE_DIR}
            ${imgui_SOURCE_DIR}/backends
            ${CMAKE_CURRENT_BINARY_DIR}/_deps/sdl-src/include
    )
endif ()


include(FetchContent)

FetchContent_Declare(
        spdlog
        URL https://codeload.github.com/gabime/spdlog/tar.gz/6fa36017cfd5731d617e1a934f0e5ea9c4445b13
        URL_HASH SHA256=5097fb362e79a2bd7247beaf1f8377ed60e274fbe83a4b33e7b73383f0279022
)

FetchContent_MakeAvailable(spdlog)


include(FetchContent)

FetchContent_Declare(
        capstone
        GIT_REPOSITORY https://github.com/capstone-engine/capstone.git
        GIT_TAG next
)

#FetchContent_MakeAvailable(capstone)

set(CMAKE_CXX_FLAGS_RELWITHASSERTS "-O2 -g -std=c++23")
set(CMAKE_C_FLAGS_RELWITHASSERTS "-O2 -g -std=c++23")

set(CMAKE_CXX_FLAGS_DEBUG "-g -Og")

set(CMAKE_EXE_LINKER_FLAGS_RELWITHASSERTS "${CMAKE_EXE_LINKER_FLAGS_RELEASE}")
set(CMAKE_SHARED_LINKER_FLAGS_RELWITHASSERTS "${CMAKE_SHARED_LINKER_FLAGS_RELEASE}")


target_link_libraries(bass-core PUBLIC SDL3::SDL3 spdlog PRIVATE bass-options)
target_link_libraries(bass PRIVATE bass-core imgui bass-options)
if (MINGW)
    target_link_libraries(imgui PUBLIC SDL3::SDL3 imm32 dwmapi)
endif()

enable_testing()
add_custom_target(bass-tests)

add_executable(bass-timer-tests EXCLUDE_FROM_ALL tests/timer_tests.cpp)
target_link_libraries(bass-timer-tests PRIVATE bass-core bass-options)
add_dependencies(bass-tests bass-timer-tests)
add_test(NAME hardware.timer COMMAND bass-timer-tests)

# Use the upstream binary vectors directly, without a BIOS or JSON conversion.
set(BASS_SST_DIR "${CMAKE_CURRENT_SOURCE_DIR}/tests/v1" CACHE PATH "SingleStepTests/ARM7TDMI v1 directory")
add_executable(bass-sst EXCLUDE_FROM_ALL tests/sst_tests.cpp ${CORE_SOURCES})
target_compile_definitions(bass-sst PRIVATE SST_TEST_MODE)
target_include_directories(bass-sst PRIVATE include include/core lib)
target_link_libraries(bass-sst PRIVATE SDL3::SDL3 spdlog)
if (MINGW)
    target_link_libraries(bass-sst PRIVATE bass-options)
endif()
add_dependencies(bass-tests bass-sst)
add_test(NAME cpu.single_step COMMAND bass-sst "${BASS_SST_DIR}")

add_executable(bass-bench EXCLUDE_FROM_ALL benchmarks/dispatch.cpp)
target_link_libraries(bass-bench PRIVATE bass-core bass-options)

add_executable(bass-core-tests EXCLUDE_FROM_ALL tests/core_tests.cpp)
target_link_libraries(bass-core-tests PRIVATE bass-core bass-options)
add_dependencies(bass-tests bass-core-tests)
add_test(NAME core.frames_and_saves COMMAND bass-core-tests)
set_tests_properties(core.frames_and_saves PROPERTIES TIMEOUT 60)

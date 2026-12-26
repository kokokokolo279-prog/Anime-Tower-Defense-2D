cmake_minimum_required(VERSION 3.20)
project(KokoEngine VERSION 0.1.0 LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "Koko Engine 0.1 currently targets Windows. A cross-platform backend can be added later.")
endif()

add_executable(KokoAnimeTD WIN32
    src/main.cpp
    src/Engine.cpp
    src/GameScene.cpp
)

target_compile_features(KokoAnimeTD PRIVATE cxx_std_17)
target_compile_definitions(KokoAnimeTD PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_include_directories(KokoAnimeTD PRIVATE src)
target_link_libraries(KokoAnimeTD PRIVATE gdiplus user32 gdi32 winmm)

if(MSVC)
    target_compile_options(KokoAnimeTD PRIVATE /W4 /permissive-)
else()
    target_compile_options(KokoAnimeTD PRIVATE -Wall -Wextra -Wpedantic)
endif()

set_target_properties(KokoAnimeTD PROPERTIES
    OUTPUT_NAME "KokoAnimeTD"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

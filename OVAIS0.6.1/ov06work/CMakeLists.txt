cmake_minimum_required(VERSION 3.21)
project(OnciVisionAIStudio VERSION 0.6.2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets)

option(ONCIVISION_ENABLE_LIBRAW "Enable LibRaw decoding for Sony ARW files" ON)
if(ONCIVISION_ENABLE_LIBRAW)
    find_package(libraw CONFIG REQUIRED)
endif()

qt_add_executable(OnciVisionAIStudio
    src/main.cpp
    src/mainwindow.cpp
    src/mainwindow.h
    src/backgroundgrouper.cpp
    src/backgroundgrouper.h
    src/rawimagedecoder.cpp
    src/rawimagedecoder.h
)

target_link_libraries(OnciVisionAIStudio PRIVATE Qt6::Widgets)

if(ONCIVISION_ENABLE_LIBRAW)
    target_link_libraries(OnciVisionAIStudio PRIVATE libraw::raw_r)
    target_compile_definitions(OnciVisionAIStudio PRIVATE ONCIVISION_WITH_LIBRAW)
    message(STATUS "LibRaw found: Sony ARW decoding enabled (thread-safe)")
endif()

if(MSVC)
    target_compile_options(OnciVisionAIStudio PRIVATE /W4 /permissive-)
endif()

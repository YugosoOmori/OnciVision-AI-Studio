cmake_minimum_required(VERSION 3.21)
project(OnciVisionAIStudio VERSION 0.6.2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets)

option(ONCIVISION_ENABLE_LIBRAW "Enable LibRaw decoding for Sony ARW files" ON)
if(ONCIVISION_ENABLE_LIBRAW)
    find_path(LIBRAW_INCLUDE_DIR NAMES libraw/libraw.h)
    find_library(LIBRAW_LIBRARY NAMES raw libraw libraw_static)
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

if(LIBRAW_INCLUDE_DIR AND LIBRAW_LIBRARY)
    target_include_directories(OnciVisionAIStudio PRIVATE ${LIBRAW_INCLUDE_DIR})
    target_link_libraries(OnciVisionAIStudio PRIVATE ${LIBRAW_LIBRARY})
    target_compile_definitions(OnciVisionAIStudio PRIVATE ONCIVISION_WITH_LIBRAW)
    message(STATUS "LibRaw found: Sony ARW decoding enabled")
else()
    message(WARNING "LibRaw not found: Sony ARW decoding is unavailable. Set LIBRAW_INCLUDE_DIR and LIBRAW_LIBRARY.")
endif()

if(MSVC)
    target_compile_options(OnciVisionAIStudio PRIVATE /W4 /permissive-)
endif()

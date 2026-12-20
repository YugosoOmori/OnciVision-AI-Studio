cmake_minimum_required(VERSION 3.21)
project(OnciVisionAIStudio VERSION 0.6.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets)

qt_add_executable(OnciVisionAIStudio
    src/main.cpp
    src/mainwindow.cpp
    src/mainwindow.h
    src/backgroundgrouper.cpp
    src/backgroundgrouper.h
)

target_link_libraries(OnciVisionAIStudio PRIVATE Qt6::Widgets)

if(MSVC)
    target_compile_options(OnciVisionAIStudio PRIVATE /W4 /permissive-)
endif()

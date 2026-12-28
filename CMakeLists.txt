cmake_minimum_required(VERSION 3.10)
project(DZ)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(DZ main.cpp)
if(MSVC)
    target_compile_options(DZ PRIVATE /utf-8)
endif()

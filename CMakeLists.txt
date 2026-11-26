cmake_minimum_required(VERSION 3.15)
project(Lab08 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(Rectangles WIN32 src/main.cpp)
target_compile_definitions(Rectangles PRIVATE UNICODE _UNICODE)
if(MSVC)
    target_compile_options(Rectangles PRIVATE /utf-8 /W4 /EHsc)
else()
    target_compile_options(Rectangles PRIVATE -Wall -Wextra)
    target_link_options(Rectangles PRIVATE -municode -static)
endif()

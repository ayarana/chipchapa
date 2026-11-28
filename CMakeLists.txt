cmake_minimum_required(VERSION 3.20)
project(chipchapa CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL3 REQUIRED CONFIG)

add_executable(chipchapa main.cpp chip8.cpp)
target_link_libraries(chipchapa PRIVATE SDL3::SDL3)

add_custom_command(TARGET chipchapa POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:SDL3::SDL3-shared> $<TARGET_FILE_DIR:chipchapa>
)

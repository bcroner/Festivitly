cmake_minimum_required(VERSION 3.16)
project(ventuno_bridge LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(ventuno_bridge SHARED ventuno_bridge.cpp)
target_compile_options(ventuno_bridge PRIVATE -Wall -Wextra -O3)

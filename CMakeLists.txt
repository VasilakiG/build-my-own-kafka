cmake_minimum_required(VERSION 3.13)
project(codecrafters-kafka)

set(CMAKE_CXX_STANDARD 23) # Enable the C++23 standard
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON) # Enables clangd/intellisense integration

add_subdirectory(src)

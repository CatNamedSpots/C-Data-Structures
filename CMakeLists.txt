cmake_minimum_required(VERSION 3.16)

project(
    C-Data-Structures
    VERSION 0.1.0
    LANGUAGES C
)

# C language standard
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Generate compilation database for clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Create executable
add_executable(cds
    src/main.c
)

# Include directories
target_include_directories(cds PRIVATE
    ${PROJECT_SOURCE_DIR}/include
)

# Compiler warnings
target_compile_options(cds PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

cmake_minimum_required(VERSION 3.16)

project(C-Data-Structures VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Options
option(CDS_ENABLE_SANITIZERS "Enable memory sanitizers" OFF)

# Sanitizers
if(CDS_ENABLE_SANITIZERS)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(
            -fsanitize=address,undefined
            -fno-omit-frame-pointer
        )

        add_link_options(
            -fsanitize=address,undefined
        )
    else()
        message(FATAL_ERROR "Unsupported compiler for sanitizers")
    endif()
endif()

# CDS library
add_library(cds STATIC
    src/core/status.c
)

target_include_directories(cds PUBLIC
    ${PROJECT_SOURCE_DIR}/include
)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(cds PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )
endif()

# Development executable
add_executable(cds_example
    src/main.c
    src/core/status.c
)

target_link_libraries(cds_example PRIVATE cds)

# Testing
include(CTest)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

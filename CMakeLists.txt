cmake_minimum_required(VERSION 3.10)
project(CourseProject2026 C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_executable(CourseProject2026 main.c monitor.c stats.c)

if(MSVC)
    target_compile_definitions(CourseProject2026 PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

if(UNIX)
    target_link_libraries(CourseProject2026 m)
endif()

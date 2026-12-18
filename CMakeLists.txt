cmake_minimum_required(VERSION 4.4)
project(coreutils C)

set(CMAKE_C_STANDARD 17)

add_executable(coreutils
        src/ls.c
        src/str_array.c
)

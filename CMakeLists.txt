cmake_minimum_required(VERSION 4.4)
project(coreutils C)

set(CMAKE_C_STANDARD 17)

add_executable(ls
        src/ls/ls.c
        src/ls/str_array.c
        src/ls/opt_parser.c
        src/ls/dir_content.c
        src/ls/output_writer.c
        src/ls/filename_escape.c
        src/ls/dyn_array.c
)

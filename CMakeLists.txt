cmake_minimum_required(VERSION 3.20)
project(w11probe C)
add_executable(w11probe w11probe.c)
target_link_libraries(w11probe ole32 uuid user32 gdi32 shell32)

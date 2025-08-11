cmake_minimum_required(VERSION 3.10)
project(VirtuMachi C)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_executable(virtumachi virtumachi.c)

if (CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(virtumachi PRIVATE -Wall -Wextra -Wpedantic -O2)
endif()

if (MSVC)
  target_compile_options(virtumachi PRIVATE /W3 /O2)
endif()

cmake_minimum_required(VERSION 3.15)
project(CivicFix LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if (MSVC)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
    add_compile_options(/W3 /utf-8)
else()
    add_compile_options(-Wall -Wextra -pthread)
endif()

# Include directories
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party
)

# Source files
set(SOURCES
    src/main.cpp
    src/auth/crypto.cpp
    src/db/Database.cpp
    src/server/Server.cpp
    third_party/sqlite3/sqlite3.c
)

# Executable
add_executable(civicfix ${SOURCES})

# System libraries
if (WIN32)
    target_link_libraries(civicfix PRIVATE ws2_32 crypt32)
else()
    target_link_libraries(civicfix PRIVATE pthread dl)
endif()

# DS Tests Executable
add_executable(ds_tests tests/ds_tests.cpp)
if (WIN32)
    target_link_libraries(ds_tests PRIVATE ws2_32)
else()
    target_link_libraries(ds_tests PRIVATE pthread)
endif()

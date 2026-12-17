#
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Hervey Wilson
#

#
# Host tests for cppcore. Built from the top-level CMakeLists.txt when BUILD_TESTS is ON.
#
project(test_cppcore VERSION 1.1.0)

# Reconfigure final output directory
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/Binaries/test)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/Binaries/test/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/Binaries/test/archive)

# Source files
include(sources.cmake)

add_executable(${PROJECT_NAME} ${SOURCES})

# Compiler
configure_target_compiler(${PROJECT_NAME})

# Linker
set(USES_GTEST ON)
configure_target_dependencies(${PROJECT_NAME})
target_link_libraries(${PROJECT_NAME} PRIVATE cppcore)

# Add to tests
gtest_discover_tests(
    ${PROJECT_NAME}
    TEST_PREFIX "${PROJECT_NAME}."
    WORKING_DIRECTORY ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}
    PROPERTIES LABELS "UnitTest;${PROJECT_NAME}")

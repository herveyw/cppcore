#
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Hervey Wilson
#

# Include the platform source files
include(sources.cmake)

add_library(cppcore INTERFACE)
target_include_directories(
    cppcore
    INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)

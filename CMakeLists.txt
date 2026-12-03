#
# Copyright (c) 2026, Hervey Wilson. All rights reserved. Licensed under the BSD 3-Clause license. See LICENSE.md in the
# project root for full license information.
#

if(ESP_PLATFORM)
    # ESP-IDF component (see idf_component.yml). In ESP-IDF's requirements pass,
    # idf_component_register returns at once, so nothing below is read there.
    # Paths are relative to this directory. The library is header-only, so there are no sources.
    idf_component_register(
        INCLUDE_DIRS "cppcore/include"
    )
    return()
endif()

cmake_minimum_required(VERSION 4.4.5)
cmake_policy(SET CMP0135 NEW)
project(cppcore VERSION 1.0.0)

# Configure shared CMake scripts
list(PREPEND CMAKE_MODULE_PATH ${PROJECT_SOURCE_DIR}/cmake)
include(ConfigureBootstrap)
include(ConfigureBuild)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_COMPILE_WARNING_AS_ERROR ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
#set(CMAKE_CXX_INCLUDE_WHAT_YOU_USE include-what-you-use)

add_subdirectory(cppcore)

# Tests build by default only when this is the top-level project, not a submodule of an application
if(PROJECT_IS_TOP_LEVEL)
    # include(CTest) rather than enable_testing() so that DartConfiguration.tcl is generated:
    # CMake Tools runs ctest in dashboard mode (-T Test), which looks for it. The global property
    # stops CTest adding its CDash targets (Nightly, Continuous, ...), which we do not use.
    set_property(GLOBAL PROPERTY CTEST_TARGETS_ADDED 1)
    include(CTest)

    if(BUILD_TESTING)
        add_subdirectory(test)
    endif()
endif()

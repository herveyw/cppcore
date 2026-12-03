# Include the platform source files
include(sources.cmake)

add_library(cppcore INTERFACE)
target_include_directories(
    cppcore
    INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)

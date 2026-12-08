cmake_minimum_required(VERSION 3.20)

project(ps5-force-120hz)

list(PREPEND CMAKE_MODULE_PATH ${CMAKE_SOURCE_DIR}/cmake)
include_directories(${CMAKE_SOURCE_DIR})

# Name of the deployable payload. Every notification / log line of the payload
# processes is tagged with it (see shared/notify.c, shared/evlog.h).
add_compile_definitions(PAYLOAD_NAME="ps5120hz.elf")

if(NOT DEFINED PROSPERO)
    message(FATAL_ERROR
        "ps5-force-120hz targets the PS5 (Prospero) only. "
        "Configure with the SDK wrapper, e.g. "
        "$PS5_PAYLOAD_SDK/bin/prospero-cmake -B build")
endif()

add_subdirectory(extern/loader/prospero-elfldr)
add_subdirectory(shared)
add_subdirectory(patch)
add_subdirectory(patch-server)
add_subdirectory(ps5120hz)

# Verifies that every CastCue source file starts with the MIT SPDX header.
# Run from anywhere:  cmake -P scripts/check_spdx.cmake
cmake_minimum_required(VERSION 3.24)

get_filename_component(castcue_root "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)

file(GLOB_RECURSE castcue_sources
    "${castcue_root}/src/*.h"
    "${castcue_root}/src/*.cpp"
    "${castcue_root}/tests/*.h"
    "${castcue_root}/tests/*.cpp")

list(FILTER castcue_sources EXCLUDE REGEX "/build/")

list(LENGTH castcue_sources castcue_count)
if(castcue_count EQUAL 0)
    message(FATAL_ERROR "check_spdx: no source files found under src/ or tests/")
endif()

set(castcue_missing "")
foreach(castcue_file IN LISTS castcue_sources)
    file(READ "${castcue_file}" castcue_head LIMIT 120)
    string(FIND "${castcue_head}" "// SPDX-License-Identifier: MIT" castcue_pos)
    if(NOT castcue_pos EQUAL 0)
        list(APPEND castcue_missing "${castcue_file}")
    endif()
endforeach()

if(castcue_missing)
    foreach(castcue_file IN LISTS castcue_missing)
        message(STATUS "check_spdx: missing header: ${castcue_file}")
    endforeach()
    list(LENGTH castcue_missing castcue_missing_count)
    message(FATAL_ERROR "check_spdx: ${castcue_missing_count} file(s) without an SPDX header")
endif()

message(STATUS "check_spdx: all ${castcue_count} source files carry the SPDX header")

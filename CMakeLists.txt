cmake_minimum_required(VERSION 3.24)

project(CastCue
    VERSION 0.2.0
    DESCRIPTION "Simple, native desktop audio player for everyday listening and live show playback"
    LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# macOS 11 Big Sur is the oldest supported release.
if(APPLE AND NOT CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS deployment target" FORCE)
endif()

# ---------------------------------------------------------------------------
# Third-party dependencies
#
# They are pinned by release-tarball URL plus SHA-256 hash via FetchContent
# (the same mechanism CPM builds on). A plain git submodule cannot be used
# because this repository uses the SHA-256 object format while upstream JUCE
# uses SHA-1, and git refuses to nest submodules with different hash
# algorithms. For offline or mirror setups, override the source location:
#
#   cmake -B build -DFETCHCONTENT_SOURCE_DIR_JUCE=/path/to/JUCE-9.0.7
#   cmake -B build -DFETCHCONTENT_SOURCE_DIR_CATCH2=/path/to/Catch2-3.16.1
#   cmake -B build -DFETCHCONTENT_SOURCE_DIR_TAGLIB=/path/to/taglib-2.3.2
# ---------------------------------------------------------------------------
include(FetchContent)

set(JUCE_BUILD_EXTRAS   OFF)
set(JUCE_BUILD_EXAMPLES OFF)
FetchContent_Declare(JUCE
    URL      https://codeload.github.com/juce-framework/JUCE/tar.gz/refs/tags/9.0.7
    URL_HASH SHA256=3c05d36036cd218d4102183e202175a73560b97b083ae3b31a39e02ea012d4d9)
FetchContent_MakeAvailable(JUCE)

# TagLib reads tags and durations (used under MPL-1.1). Static, tests off.
# Pinned to the official release tarball, which bundles its utfcpp dependency.
set(castcue_saved_build_shared_libs "${BUILD_SHARED_LIBS}")
set(BUILD_SHARED_LIBS OFF)
set(BUILD_TESTING OFF)
FetchContent_Declare(taglib
    URL      https://github.com/taglib/taglib/releases/download/v2.3.2/taglib-2.3.2.tar.gz
    URL_HASH SHA256=3ca2d8afaa7f1cf7f6ed10e511ebc368bfacd6dcaa3dbfa690b89e502e8963dc)
FetchContent_MakeAvailable(taglib)
set(BUILD_SHARED_LIBS "${castcue_saved_build_shared_libs}")

# Interface strings for both languages, embedded into the binary.
juce_add_binary_data(CastCueData
    NAMESPACE castcue
    HEADER_NAME CastCueBinaryData.h
    SOURCES
        resources/i18n/en.json
        resources/i18n/zh_CN.json)

add_subdirectory(src/model)
add_subdirectory(src/formats)
add_subdirectory(src/audio)
add_subdirectory(src/control)
add_subdirectory(src/ui)
add_subdirectory(src/app)

option(CASTCUE_BUILD_TESTS "Build the CastCue test suite" ON)
if(CASTCUE_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

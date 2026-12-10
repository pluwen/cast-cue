add_library(castcue_formats STATIC
    FormatRegistry.cpp
    TagReader.cpp)

target_include_directories(castcue_formats PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# MP3 decoding uses JUCE's built-in decoder; AAC/M4A uses the system codecs
# (CoreAudio on macOS, Media Foundation on Windows).
target_compile_definitions(castcue_formats PUBLIC
    JUCE_USE_MP3AUDIOFORMAT=1
    JUCE_USE_FLAC=1
    JUCE_USE_OGGVORBIS=1)

target_link_libraries(castcue_formats PUBLIC
    juce::juce_audio_formats
    juce::juce_core
    tag
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)

# TagLib's build only exposes its include directories for installed use. In
# the build tree its headers are spread over subdirectories (toolkit, mpeg,
# ...) and included flat, exactly like taglib's own CMake does, so mirror
# those directories here.
file(GLOB castcue_taglib_entries LIST_DIRECTORIES true "${taglib_SOURCE_DIR}/taglib/*")
set(castcue_taglib_dirs)
foreach(castcue_entry ${castcue_taglib_entries})
    if(IS_DIRECTORY "${castcue_entry}")
        list(APPEND castcue_taglib_dirs "${castcue_entry}")
    endif()
endforeach()

target_include_directories(castcue_formats PUBLIC
    ${taglib_SOURCE_DIR}
    ${taglib_SOURCE_DIR}/taglib
    ${castcue_taglib_dirs}
    ${taglib_BINARY_DIR})

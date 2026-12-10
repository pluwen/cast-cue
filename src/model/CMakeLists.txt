add_library(castcue_model STATIC
    NaturalSort.cpp
    DailyPlaylist.cpp)

target_include_directories(castcue_model PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(castcue_model PUBLIC
    juce::juce_core
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)

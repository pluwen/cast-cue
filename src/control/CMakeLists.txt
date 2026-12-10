add_library(castcue_control STATIC
    DailyController.cpp
    ShowController.cpp
    ShowTransport.cpp)

target_include_directories(castcue_control PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(castcue_control PUBLIC
    castcue_model
    castcue_audio
    castcue_formats
    juce::juce_data_structures
    juce::juce_core
    juce::juce_events
    juce::juce_audio_formats
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)

add_library(castcue_audio STATIC
    GainRamp.cpp
    LevelMeterState.cpp
    Voice.cpp
    DailyPlayer.cpp
    ShowPlayer.cpp
    AudioEngine.cpp)

target_include_directories(castcue_audio PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(castcue_audio PUBLIC
    juce::juce_audio_devices
    juce::juce_audio_utils
    juce::juce_audio_formats
    juce::juce_core
    juce::juce_events
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)

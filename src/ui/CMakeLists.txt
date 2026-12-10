add_library(castcue_ui STATIC
    CastCueLookAndFeel.cpp
    Localization.cpp
    PlaylistTable.cpp
    DailyModeView.cpp
    ShowModeView.cpp
    SettingsDialog.cpp
    MainWindow.cpp)

target_include_directories(castcue_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_compile_definitions(castcue_ui PUBLIC CASTCUE_VERSION="${PROJECT_VERSION}")

target_link_libraries(castcue_ui PUBLIC
    castcue_control
    juce::juce_gui_basics
    juce::juce_audio_utils
    juce::juce_core
    CastCueData
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)

add_library(castcue_ui STATIC
    CastCueLookAndFeel.cpp
    Localization.cpp
    PlaylistTable.cpp
    DailyModeView.cpp
    ShowModeView.cpp
    SettingsDialog.cpp
    MainWindow.cpp)

target_include_directories(castcue_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

juce_add_binary_data(castcue_ui_brand SOURCES
    ${CMAKE_SOURCE_DIR}/resources/icons/CastCue.png
    ${CMAKE_SOURCE_DIR}/resources/icons/hugeicons/play.svg
    ${CMAKE_SOURCE_DIR}/resources/icons/hugeicons/pause.svg
    ${CMAKE_SOURCE_DIR}/resources/icons/hugeicons/stop.svg
    ${CMAKE_SOURCE_DIR}/resources/icons/hugeicons/arrow-left-double.svg
    ${CMAKE_SOURCE_DIR}/resources/icons/hugeicons/arrow-right-double.svg
    ${CMAKE_SOURCE_DIR}/resources/icons/hugeicons/lock.svg
    ${CMAKE_SOURCE_DIR}/resources/icons/hugeicons/lock-open.svg
    ${CMAKE_SOURCE_DIR}/resources/icons/hugeicons/volume-mute-01.svg)

target_link_libraries(castcue_ui PUBLIC
    castcue_control
    castcue_ui_brand
    juce::juce_gui_basics
    juce::juce_audio_utils
    juce::juce_core
    CastCueData
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)

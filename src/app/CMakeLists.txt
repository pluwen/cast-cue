juce_add_gui_app(CastCue
    PRODUCT_NAME  "CastCue"
    COMPANY_NAME  "CastCue project"
    BUNDLE_ID     "org.castcue.CastCue"
    VERSION       ${PROJECT_VERSION})

target_sources(CastCue PRIVATE
    Main.cpp
    AppSettings.cpp
    AppSettings.h)

target_compile_definitions(CastCue PRIVATE
    CASTCUE_VERSION="${PROJECT_VERSION}"
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0)

target_link_libraries(CastCue PRIVATE
    castcue_control
    castcue_ui
    castcue_formats
    castcue_audio
    castcue_model
    juce::juce_gui_basics
    juce::juce_data_structures
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)

juce_add_gui_app(CastCue
    PRODUCT_NAME  "CastCue"
    COMPANY_NAME  "CastCue project"
    BUNDLE_ID     "org.castcue.CastCue"
    VERSION       ${PROJECT_VERSION})

# JUCE bakes the icon into the bundle plist at configure time, so the icon
# property must be set before that pipeline runs. juce_add_gui_app() always
# runs it internally, so set the property and re-run the bundle generation.
set(CASTCUE_APP_ICON ${CMAKE_SOURCE_DIR}/resources/icons/CastCue.png)
set_target_properties(CastCue PROPERTIES
    JUCE_ICON_BIG "${CASTCUE_APP_ICON}")
_juce_generate_icon(CastCue CastCue)
_juce_write_configure_time_info(CastCue)
_juce_configure_bundle(CastCue CastCue)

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

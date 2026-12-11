include(FetchContent)

# Catch2 drives the unit tests. It is a build-time dependency only and never
# ships with CastCue.
set(CATCH_INSTALL_DOCS   OFF)
set(CATCH_INSTALL_EXTRAS OFF)
FetchContent_Declare(Catch2
    URL      https://codeload.github.com/catchorg/Catch2/tar.gz/refs/tags/v3.16.1
    URL_HASH SHA256=d16bd1b8b2364918bd472cb216394acb93bde6784890df0d91bccfb3f28d777d)
FetchContent_MakeAvailable(Catch2)

add_executable(castcue_tests
    unit/VersionTests.cpp
    unit/JuceSmokeTests.cpp
    unit/NaturalSortTests.cpp
    unit/DailyPlaylistTests.cpp
    unit/DailyControllerTests.cpp
    unit/ShowTests.cpp
    unit/ShowTransportTests.cpp
    unit/ShowShortcutsTests.cpp
    unit/ShowControllerTests.cpp
    unit/ShowPlayerTests.cpp
    unit/FormatRegistryTests.cpp
    unit/GainRampTests.cpp
    unit/DailyPlayerTests.cpp)

target_compile_definitions(castcue_tests PRIVATE
    CASTCUE_VERSION="${PROJECT_VERSION}")

target_link_libraries(castcue_tests PRIVATE
    Catch2::Catch2WithMain
    juce::juce_core
    juce::juce_audio_devices
    castcue_model
    castcue_control
    castcue_formats
    castcue_audio
    juce::juce_recommended_config_flags)

add_test(NAME castcue_tests COMMAND castcue_tests)

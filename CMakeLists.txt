cmake_minimum_required(VERSION 3.22)

# The oldest macOS the plug-ins run on. Left unset, the toolchain targets the
# SDK's own version (macOS 26 with Xcode 26), and the binaries refuse to load on
# anything older. 10.13 is the oldest target current Xcode still supports. It
# has to be set before project(), and an empty value cached by an earlier
# configure is replaced too.
if(NOT CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version" FORCE)
endif()

project(TapeStop VERSION 0.2.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---------------------------------------------------------------------------
# JUCE acquisition
#
# Default: pull a pinned JUCE release via FetchContent (single source of truth,
# no submodules to keep in sync).
#
# Override: pass -DJUCE_PATH=/path/to/JUCE to use a local/vendored checkout
# instead. Useful in locked-down CI / containers where cloning from GitHub is
# blocked by network policy.
# ---------------------------------------------------------------------------
if(DEFINED JUCE_PATH)
    message(STATUS "TapeStop: using vendored JUCE at ${JUCE_PATH}")
    add_subdirectory(${JUCE_PATH} juce_build)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.4
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

# AAX (Pro Tools) is built on macOS and Windows only, as Avid supports. JUCE
# includes the AAX SDK. Unsigned, it loads in Pro Tools Developer; the retail
# Pro Tools needs it signed with PACE's wraptool first.
set(TAPESTOP_FORMATS VST3 AU Standalone)
if(APPLE OR WIN32)
    list(APPEND TAPESTOP_FORMATS AAX)
endif()

juce_add_plugin(TapeStop
    COMPANY_NAME                "ZandersAudio"
    BUNDLE_ID                   com.zandersaudio.tapestop
    PLUGIN_MANUFACTURER_CODE    Zand
    PLUGIN_CODE                 Tstp
    FORMATS                     ${TAPESTOP_FORMATS}
    PRODUCT_NAME                "Tape Stop"
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx Modulation
    AU_MAIN_TYPE                kAudioUnitType_Effect
    AAX_IDENTIFIER              com.zandersaudio.tapestop
    AAX_CATEGORY                AAX_ePlugInCategory_Modulation
    DISABLE_AAX_MULTI_MONO      TRUE)

juce_generate_juce_header(TapeStop)

# Embed the editor's fonts (Barlow Condensed + IBM Plex Mono, OFL) as BinaryData,
# as the Zanders Plugins Designs system requires.
juce_add_binary_data(TapeStopData SOURCES
    Fonts/BarlowCondensed-SemiBold.ttf
    Fonts/BarlowCondensed-Bold.ttf
    Fonts/IBMPlexMono-Medium.ttf)

target_sources(TapeStop PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Zanders/ZandersTheme.cpp
    Source/Zanders/ZandersLookAndFeel.cpp
    Source/Zanders/ZandersPresetManager.cpp)

target_compile_definitions(TapeStop
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        # In Pro Tools a real-time insert only, as Pre-Drop is: not offered
        # as an AudioSuite (offline clip) process, which it isn't built for.
        JucePlugin_AAXDisableAudioSuite=1)

target_link_libraries(TapeStop
    PRIVATE
        TapeStopData
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# Real-time-safety check (clang RealtimeSanitizer). Opt-in, CI-only: builds a
# tiny console driver that runs the audio-thread DSP under -fsanitize=realtime,
# so any malloc / lock / syscall reached on the audio thread fails the build.
# Needs clang >= 20; see .github/workflows/quality.yml. OFF for normal builds,
# so MSVC / release / analysis builds are completely unaffected.
# ---------------------------------------------------------------------------
option(TAPESTOP_RT_SANITIZE "Build rt_check with clang RealtimeSanitizer (needs clang>=20)" OFF)

if(TAPESTOP_RT_SANITIZE)
    juce_add_console_app(rt_check PRODUCT_NAME "rt_check")
    juce_generate_juce_header(rt_check)
    set_target_properties(rt_check PROPERTIES EXCLUDE_FROM_ALL TRUE)
    # Same translation units as the plugin (the driver builds the real processor,
    # whose createEditor() pulls in the editor + its look-and-feel + font data).
    target_sources(rt_check PRIVATE
        Tests/rt_check.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/Zanders/ZandersTheme.cpp
        Source/Zanders/ZandersLookAndFeel.cpp
        Source/Zanders/ZandersPresetManager.cpp)
    target_include_directories(rt_check PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Source)
    target_compile_definitions(rt_check PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JucePlugin_Name="Tape Stop"
        "TAPESTOP_RT_NONBLOCKING=[[clang::nonblocking]]")   # CMake passes brackets fine inside quotes
    target_compile_options(rt_check PRIVATE -fsanitize=realtime)
    target_link_options   (rt_check PRIVATE -fsanitize=realtime)
    target_link_libraries(rt_check PRIVATE
        TapeStopData                                        # embedded fonts (BinaryData) used by the editor
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_recommended_config_flags)
endif()

# ---------------------------------------------------------------------------
# Unit tests for the DSP core (TapeStopEngine), headless and framework-free, and
# for the presets (which need JUCE's GUI). Run with: ctest --test-dir build
# ---------------------------------------------------------------------------
option(TAPESTOP_BUILD_TESTS "Build TapeStopEngine unit tests" ON)
option(TAPESTOP_ENABLE_COVERAGE "Instrument the unit tests for gcov/llvm coverage" OFF)

if(TAPESTOP_BUILD_TESTS)
    enable_testing()

    add_executable(TapeStopTests Tests/TapeStopEngineTests.cpp)
    target_include_directories(TapeStopTests PRIVATE Source)
    target_compile_definitions(TapeStopTests PRIVATE
        JUCE_STANDALONE_APPLICATION=1
        JUCE_USE_CURL=0
        JUCE_WEB_BROWSER=0)
    # Coverage builds leave out JUCE's recommended config flags: they add -O3
    # after the target's own options, which would override the -O0 below.
    target_link_libraries(TapeStopTests
        PRIVATE
            juce::juce_audio_basics
            $<$<NOT:$<BOOL:${TAPESTOP_ENABLE_COVERAGE}>>:juce::juce_recommended_config_flags>
            juce::juce_recommended_warning_flags)

    # Coverage instrumentation for the DSP core, fed to SonarQube from CI. Only
    # the test target is instrumented, and -O0 keeps gcov's line and branch
    # counts honest (at -O3 the optimiser merges and duplicates branches).
    if(TAPESTOP_ENABLE_COVERAGE)
        target_compile_options(TapeStopTests PRIVATE --coverage -O0 -g)
        target_link_options(TapeStopTests PRIVATE --coverage)
    endif()

    add_test(NAME TapeStopEngine COMMAND TapeStopTests)

    # The tempo-sync note values and their length in ms: plain C++, no JUCE.
    add_executable(TapeStopSyncTests Tests/TempoSyncTests.cpp)
    target_include_directories(TapeStopSyncTests PRIVATE Source)
    if(TAPESTOP_ENABLE_COVERAGE)                         # TempoSync.h counts towards coverage too
        target_compile_options(TapeStopSyncTests PRIVATE --coverage -O0 -g)
        target_link_options(TapeStopSyncTests PRIVATE --coverage)
    endif()
    add_test(NAME TempoSync COMMAND TapeStopSyncTests)

    # The presets: the real processor's PresetManager in a temporary folder,
    # and the editor's preset window and panel driven headlessly. Built from the
    # same translation units as the plugin, like rt_check.
    juce_add_console_app(TapeStopPresetTests PRODUCT_NAME "TapeStopPresetTests")
    juce_generate_juce_header(TapeStopPresetTests)
    target_sources(TapeStopPresetTests PRIVATE
        Tests/PresetTests.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/Zanders/ZandersTheme.cpp
        Source/Zanders/ZandersLookAndFeel.cpp
        Source/Zanders/ZandersPresetManager.cpp)
    target_include_directories(TapeStopPresetTests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Source)
    target_compile_definitions(TapeStopPresetTests PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_MODAL_LOOPS_PERMITTED=1                        # lets the test pump the message loop
        JucePlugin_Name="Tape Stop")
    target_link_libraries(TapeStopPresetTests PRIVATE
        TapeStopData
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

    # JUCE's GUI needs an X display on Linux: run inside a virtual one when there is xvfb-run.
    set(TAPESTOP_GUI_TEST_LAUNCHER "")
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        find_program(XVFB_RUN xvfb-run)
        if(XVFB_RUN)
            set(TAPESTOP_GUI_TEST_LAUNCHER ${XVFB_RUN} -a)
        endif()
    endif()
    add_test(NAME TapeStopPresets COMMAND ${TAPESTOP_GUI_TEST_LAUNCHER} $<TARGET_FILE:TapeStopPresetTests>)
endif()

# ---------------------------------------------------------------------------
# Performance micro-benchmark (nanobench). Opt-in, CI-only: builds a console app
# that times the real processBlock and writes a github-action-benchmark JSON for
# the trend dashboard (.github/workflows/perf.yml). Fetches nanobench, used
# header-only. OFF for normal builds.
# ---------------------------------------------------------------------------
option(TAPESTOP_BUILD_BENCH "Build the perf_bench micro-benchmark (fetches nanobench)" OFF)

if(TAPESTOP_BUILD_BENCH)
    include(FetchContent)
    FetchContent_Declare(nanobench
        GIT_REPOSITORY https://github.com/martinus/nanobench.git
        GIT_TAG        v4.3.11
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(nanobench)

    juce_add_console_app(perf_bench PRODUCT_NAME "perf_bench")
    juce_generate_juce_header(perf_bench)
    set_target_properties(perf_bench PROPERTIES EXCLUDE_FROM_ALL TRUE)
    # Same translation units as the plugin (the bench builds the real processor,
    # whose createEditor() pulls in the editor + its look-and-feel + font data).
    target_sources(perf_bench PRIVATE
        Tests/perf_bench.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/Zanders/ZandersTheme.cpp
        Source/Zanders/ZandersLookAndFeel.cpp
        Source/Zanders/ZandersPresetManager.cpp)
    target_include_directories(perf_bench PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Source
        ${nanobench_SOURCE_DIR}/src/include)   # header-only: we define ANKERL_NANOBENCH_IMPLEMENT ourselves
    target_compile_definitions(perf_bench PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JucePlugin_Name="Tape Stop")
    target_link_libraries(perf_bench PRIVATE
        TapeStopData                               # embedded fonts (BinaryData) used by the editor
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_recommended_config_flags)
endif()

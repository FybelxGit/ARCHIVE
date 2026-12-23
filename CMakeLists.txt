cmake_minimum_required(VERSION 3.22)
project(ARCHIVE VERSION 0.1.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")
include(FetchContent)

# JUCE and clap-juce-extensions: local checkouts (-DJUCE_DIR=..., -DCLAP_JUCE_EXTENSIONS_DIR=...) or from GitHub
if(DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)
endif()
if(MINGW)
    set(ARCHIVE_CLAP OFF)     # the cross build from Linux makes the VST3 and the app; the CLAP comes from the MSVC build
elseif(DEFINED CLAP_JUCE_EXTENSIONS_DIR)
    set(ARCHIVE_CLAP ON)
    set(ARCHIVE_CJE ${CLAP_JUCE_EXTENSIONS_DIR})
    add_subdirectory(${ARCHIVE_CJE} clap-juce-extensions EXCLUDE_FROM_ALL)
else()
    set(ARCHIVE_CLAP ON)
    FetchContent_Declare(clap_juce_extensions GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git
        GIT_TAG cacbc07d54a86f35c2c4430ab37cdb57b6b746da GIT_SUBMODULES_RECURSE ON)
    FetchContent_GetProperties(clap_juce_extensions)
    if(NOT clap_juce_extensions_POPULATED)
        FetchContent_Populate(clap_juce_extensions)
        add_subdirectory(${clap_juce_extensions_SOURCE_DIR} ${clap_juce_extensions_BINARY_DIR} EXCLUDE_FROM_ALL)
    endif()
    set(ARCHIVE_CJE ${clap_juce_extensions_SOURCE_DIR})
endif()

juce_add_binary_data(archive_data HEADER_NAME ArchiveData.h NAMESPACE ArchiveData SOURCES
    Source/assets/face_night.jpg Source/assets/face_day.jpg Source/assets/Almendra-Italic.ttf Source/assets/Inter-Bold.otf)
set_target_properties(archive_data PROPERTIES POSITION_INDEPENDENT_CODE ON)
set(ARCHIVE_SOURCES Source/Processor.cpp Source/Editor.cpp Source/Engraving.cpp)
if(MINGW)
    list(APPEND ARCHIVE_SOURCES Source/MinGWSupport.cpp)
endif()
if(CMAKE_CROSSCOMPILING)
    set(ARCHIVE_MANIFEST FALSE)     # a foreign plug-in cannot be run to write its moduleinfo
else()
    set(ARCHIVE_MANIFEST TRUE)
endif()

set(ARCHIVE_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND ARCHIVE_FORMATS AU)
endif()
juce_add_plugin(ARCHIVE
    COMPANY_NAME "Fybel Audio" BUNDLE_ID "com.fybelaudio.archive" PLUGIN_MANUFACTURER_CODE Fybl PLUGIN_CODE Arcv
    FORMATS ${ARCHIVE_FORMATS} PRODUCT_NAME "ARCHIVE" IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE
    VST3_CATEGORIES Instrument Sampler AU_MAIN_TYPE kAudioUnitType_MusicDevice COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_AUTO_MANIFEST ${ARCHIVE_MANIFEST} ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Source/assets/icon.png")
target_sources(ARCHIVE PRIVATE ${ARCHIVE_SOURCES})
target_compile_definitions(ARCHIVE PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(ARCHIVE PRIVATE archive_data juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)
if(ARCHIVE_CLAP)
    clap_juce_extensions_plugin(TARGET ARCHIVE CLAP_ID "com.fybelaudio.archive" CLAP_FEATURES instrument sampler stereo CLAP_USE_JUCE_PARAMETER_RANGES DISCRETE)
endif()

# ---- tests
add_executable(archive_find_test tools/find_test.cpp)
if(ARCHIVE_CLAP)
    add_executable(archive_clap_test tools/clap_host_test.cpp)
    target_include_directories(archive_clap_test PRIVATE ${ARCHIVE_CJE}/clap-libs/clap/include)
    target_link_libraries(archive_clap_test PRIVATE ${CMAKE_DL_LIBS})
endif()
juce_add_console_app(archive_host_test PRODUCT_NAME "archive_host_test")
target_sources(archive_host_test PRIVATE tools/host_test.cpp $<$<BOOL:${MINGW}>:Source/MinGWSupport.cpp>)
target_compile_definitions(archive_host_test PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(archive_host_test PRIVATE juce::juce_audio_processors juce::juce_gui_basics PUBLIC juce::juce_recommended_config_flags)

# ---- pictures and films of the real plug-in
juce_add_console_app(archive_film PRODUCT_NAME "archive_film")
target_sources(archive_film PRIVATE tools/film.cpp ${ARCHIVE_SOURCES})
target_include_directories(archive_film PRIVATE Source)
target_compile_definitions(archive_film PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="ARCHIVE" JucePlugin_Build_Standalone=0)
target_link_libraries(archive_film PRIVATE archive_data juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)

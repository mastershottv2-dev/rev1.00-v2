cmake_minimum_required(VERSION 3.24)
project(REV100_VST VERSION 2.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE 8 - GUI NATYWNE (juce_gui_basics). Bez WebView2: panel rysowany przez
# juce::Graphics z grafik PNG (assets/) pakowanych do BinaryData.
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(REV100_VST
    PRODUCT_NAME "REV100"             # nazwa artefaktu: REV100.vst3
    PLUGIN_NAME "REV100"
    COMPANY_NAME "REV100 Emulation"
    PLUGIN_CODE Rev1
    BUNDLE_ID "com.rev100emulation.rev100"
    FORMATS VST3                      # tylko VST3 - bez wersji Standalone
    VST3_CATEGORIES "Fx"
    DESCRIPTION "Yamaha REV100 Digital Reverberator - VST3 emulation, 99 presets, native JUCE GUI + PNG skin, no MIDI"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
)

target_sources(REV100_VST PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

# ---------------------------------------------------------------------------
# Grafiki panelu (@3x PNG) pakowane do wtyczki jako BinaryData.
# Podmiana skorki = podmiana plikow w assets/ + przebudowa.
# ---------------------------------------------------------------------------
juce_add_binary_data(REV100_ASSETS SOURCES
    assets/panel_plate.png
    assets/wordmark.png
    assets/strip_line.png
    assets/band_blue.png
    assets/legend.png
    assets/knob_ring_60.png
    assets/knob_ring_52.png
    assets/knob_cap_46.png
    assets/knob_cap_38.png
    assets/led_on.png
    assets/led_off.png
    assets/btn_up.png
    assets/btn_up_pressed.png
    assets/btn_down.png
    assets/btn_down_pressed.png
    assets/btn_blank.png
    assets/btn_blank_pressed.png
    assets/power_on.png
    assets/power_off.png
    assets/screen_frame.png
    assets/screen_glass.png
    assets/screen_glare.png
    assets/screen_glow.png
    assets/digit_0.png
    assets/digit_1.png
    assets/digit_2.png
    assets/digit_3.png
    assets/digit_4.png
    assets/digit_5.png
    assets/digit_6.png
    assets/digit_7.png
    assets/digit_8.png
    assets/digit_9.png
    assets/digit_dash.png
    assets/digit_u.png
)
target_link_libraries(REV100_VST PRIVATE REV100_ASSETS)

# Zrodla sa w UTF-8 (polskie znaki w UI). MSVC bez /utf-8 traktuje je jako cp1252
# i psuje polskie znaki oraz escape'y \uXXXX w literach - dlatego wymuszamy UTF-8.
if (MSVC)
    target_compile_options(REV100_VST PRIVATE /utf-8)
endif()

target_compile_definitions(REV100_VST PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_AAX=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
)

# opcjonalna kopia VST3 do systemowego folderu po buildzie (tylko Windows).
# Domyslnie WYLACZONE - na GitHub Actions nie ma uprawnien do Program Files.
option(REV100_COPY_TO_VST3_DIR "Kopiuj REV100.vst3 do C:/Program Files/Common Files/VST3" OFF)
if (WIN32 AND REV100_COPY_TO_VST3_DIR)
    # JUCE trzyma te ustawienia jako wlasciwosci z prefiksem JUCE_
    set_target_properties(REV100_VST PROPERTIES
        JUCE_COPY_PLUGIN_AFTER_BUILD TRUE
        JUCE_VST3_COPY_DIR "$ENV{ProgramFiles}/Common Files/VST3"
    )
endif()

# --- moduly JUCE -----------------------------------------------------------
# UWAGA: w JUCE nie ma polecenia `juce_link_modules` (blad z pierwszego buildu:
# "Unknown CMake command juce_link_modules"). Moduly podpina sie zwyklym
# target_link_libraries na cele interfejsowe juce::*.
target_link_libraries(REV100_VST
    PRIVATE
        juce::juce_audio_utils          # przynosi audio_processors/formats/devices
        juce::juce_audio_processors
        juce::juce_gui_basics
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

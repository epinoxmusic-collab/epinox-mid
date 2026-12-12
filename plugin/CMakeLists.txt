cmake_minimum_required(VERSION 3.22)

# JUCE e clonado em external/JUCE (o CI faz isso; localmente: git clone --depth 1 https://github.com/juce-framework/JUCE external/JUCE)
if(NOT TARGET juce::juce_audio_utils)
  add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../external/JUCE ${CMAKE_BINARY_DIR}/JUCE)
endif()

# Instrumento VST3 com entrada e saida MIDI. O Ableton Live nao abre VST3 declarado como
# "MIDI effect" (verificado com o probe), por isso o plugin e um instrumento (IS_SYNTH).
juce_add_plugin(EpinoxMidi
  COMPANY_NAME "Epinox Music"
  BUNDLE_ID com.epinoxmusic.midi
  PLUGIN_MANUFACTURER_CODE Epnx
  PLUGIN_CODE EpMd
  PRODUCT_NAME "EpinoxMidi"
  PLUGIN_NAME "EPINOX MIDI"
  VERSION ${PROJECT_VERSION}
  FORMATS VST3
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT TRUE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE
  VST3_CATEGORIES Instrument Synth)

# arte do cabecalho (recorte do mockup) embutida no plugin
juce_add_binary_data(EpinoxAssets SOURCES assets/header.jpg)

target_sources(EpinoxMidi PRIVATE
  PluginProcessor.cpp
  PluginProcessor.h
  PluginEditor.cpp
  PluginEditor.h)

target_compile_definitions(EpinoxMidi PUBLIC
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0)

# textos em UTF-8 (portugues com acentos) tambem no MSVC
if(MSVC)
  target_compile_options(EpinoxMidi PUBLIC /utf-8)
endif()

target_link_libraries(EpinoxMidi
  PRIVATE
    epinox_core
    EpinoxAssets
    juce::juce_audio_utils
  PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags)

# Ferramenta de desenvolvimento: renderiza o editor sem janela e grava PNGs (usada no CI para conferir o layout).
juce_add_console_app(EpinoxUiSnapshot PRODUCT_NAME "EpinoxUiSnapshot")
target_sources(EpinoxUiSnapshot PRIVATE UiSnapshot.cpp)
target_compile_definitions(EpinoxUiSnapshot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(EpinoxUiSnapshot PRIVATE EpinoxMidi epinox_core juce::juce_audio_utils juce::juce_recommended_config_flags)

# Validacao automatica do plugin no CI (processador + interface com host falso); ver PluginCheck.cpp
juce_add_console_app(EpinoxPluginCheck PRODUCT_NAME "EpinoxPluginCheck")
target_sources(EpinoxPluginCheck PRIVATE PluginCheck.cpp)
target_compile_definitions(EpinoxPluginCheck PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(EpinoxPluginCheck PRIVATE EpinoxMidi epinox_core juce::juce_audio_utils juce::juce_recommended_config_flags)

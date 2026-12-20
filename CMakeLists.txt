cmake_minimum_required(VERSION 3.22)

# macOS: binario universal (Apple Silicon + Intel). Minimo macOS 10.13 na parte Intel (Ableton Live 10.1+ em Macs
# antigos e via Rosetta); a parte Apple Silicon comeca no macOS 11 por definicao. Precisa vir antes de project().
if(APPLE)
  set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Arquiteturas do macOS" FORCE)
  set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "macOS minimo" FORCE)
endif()

project(EpinoxMidi VERSION 1.0.5 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(EPINOX_BUILD_PLUGIN "Compila o plugin VST3 (requer external/JUCE)" OFF)

# Core: C++ padrao, somente headers, sem JUCE.
add_library(epinox_core INTERFACE)
target_include_directories(epinox_core INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(epinox_core INTERFACE cxx_std_20)

function(epinox_warnings target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /permissive-)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
  endif()
endfunction()

add_executable(epinox_tests tests/TestMain.cpp)
target_link_libraries(epinox_tests PRIVATE epinox_core)
epinox_warnings(epinox_tests)

add_executable(epinox_gen tools/epinox_gen.cpp)
target_link_libraries(epinox_gen PRIVATE epinox_core)
epinox_warnings(epinox_gen)

enable_testing()
add_test(NAME epinox_tests COMMAND epinox_tests)

if(EPINOX_BUILD_PLUGIN)
  add_subdirectory(plugin)
endif()

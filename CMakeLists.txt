cmake_minimum_required(VERSION 3.16)
project(bnrl VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# ---------------------------------------------------------------------------
# bnrl_core — static library: math + dsp + physics (Layers 0-2).
# Extended as modules are added; keep this list in sync with tech.md.
# ---------------------------------------------------------------------------
add_library(bnrl_core STATIC
  src/math/vec3.hpp
  src/math/audio_buffer.hpp
  src/dsp/rng.hpp
  src/util/log.hpp
  src/util/version.hpp
  src/util/version.cpp
)
target_include_directories(bnrl_core PUBLIC src)

# ---------------------------------------------------------------------------
# bnrl_tool — Phase 1 CLI: loads vocals.wav -> renders -> test_output.wav.
# Currently a foundation self-test stub until the engine lands.
# ---------------------------------------------------------------------------
add_executable(bnrl_tool src/main.cpp)
target_link_libraries(bnrl_tool PRIVATE bnrl_core)

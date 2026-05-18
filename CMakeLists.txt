cmake_minimum_required(VERSION 3.24)

project(crypto_lunaticos_obs_native_plugin VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

# ---------------------------------------------------------------------------
# Options
# ---------------------------------------------------------------------------

option(CL_OBS_NATIVE_STRICT_DEPS
  "Fail CMake configure when OBS/Qt development packages are missing." ON
)

option(CL_OBS_SDK_AUTO_FIND
  "Try to locate the OBS SDK inside the project tree (.obs-sdk/) automatically."
  ON
)

# ---------------------------------------------------------------------------
# OBS SDK – custom Find modules (uses .obs-sdk/ in the monorepo root)
# ---------------------------------------------------------------------------

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

if(CL_OBS_SDK_AUTO_FIND AND NOT OBS_SDK_DIR)
  get_filename_component(_monorepo_root "${CMAKE_CURRENT_SOURCE_DIR}" DIRECTORY)
  if(EXISTS "${_monorepo_root}/.obs-sdk")
    set(OBS_SDK_DIR "${_monorepo_root}/.obs-sdk" CACHE PATH "Path to OBS SDK directory")
    message(STATUS "Found OBS SDK at ${OBS_SDK_DIR}")
  endif()
  unset(_monorepo_root)
endif()

find_package(libobs REQUIRED)
find_package(obs-frontend-api REQUIRED)

# ---------------------------------------------------------------------------
# Qt6 – installed SDK (set CMAKE_PREFIX_PATH or Qt6_DIR)
# ---------------------------------------------------------------------------

find_package(Qt6 REQUIRED COMPONENTS Widgets Network)

# ---------------------------------------------------------------------------
# Target definition
# ---------------------------------------------------------------------------

add_library(crypto-lunaticos-obs MODULE
  src/bridge-client.cpp
  src/multistream-manager.cpp
  src/plugin-dock.cpp
  src/plugin-main.cpp
)

target_include_directories(crypto-lunaticos-obs
  PRIVATE
    include
    src
)

target_compile_definitions(crypto-lunaticos-obs
  PRIVATE
    CL_OBS_NATIVE_PLUGIN_VERSION="${PROJECT_VERSION}"
)

target_link_libraries(crypto-lunaticos-obs
  PRIVATE
    OBS::libobs
    OBS::obs-frontend-api
    Qt6::Widgets
    Qt6::Network
)

set_target_properties(crypto-lunaticos-obs PROPERTIES
  OUTPUT_NAME "crypto-lunaticos-obs"
  PREFIX ""
)

install(TARGETS crypto-lunaticos-obs
  LIBRARY DESTINATION obs-plugins/64bit
  RUNTIME DESTINATION obs-plugins/64bit
)

install(DIRECTORY data/
  DESTINATION data/obs-plugins/crypto-lunaticos-obs
)

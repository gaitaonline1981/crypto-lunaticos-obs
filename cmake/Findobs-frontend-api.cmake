#[==[
FindObsFrontendApi
------------------

Finds the OBS frontend API library.

Imported Targets
^^^^^^^^^^^^^^^^

This module defines the following imported targets:

``OBS::obs-frontend-api``
  The obs-frontend-api library, if found.

Result Variables
^^^^^^^^^^^^^^^^

``obs-frontend-api_FOUND``
  True if obs-frontend-api headers and library were found.
``obs-frontend-api_INCLUDE_DIRS``
  Include directories for obs-frontend-api.
``obs-frontend-api_LIBRARIES``
  The obs-frontend-api import library.

Hints
^^^^^

Set ``OBS_SDK_DIR`` to the root of a custom OBS SDK layout.
Otherwise, the module searches relative to the project source directory.
]==]

include(FindPackageHandleStandardArgs)

set(_fe_SEARCH_DIRS)

if(OBS_SDK_DIR)
  list(APPEND _fe_SEARCH_DIRS "${OBS_SDK_DIR}")
endif()

if(CMAKE_SOURCE_DIR)
  list(APPEND _fe_SEARCH_DIRS "${CMAKE_SOURCE_DIR}/.obs-sdk")
endif()

if(CMAKE_CURRENT_SOURCE_DIR)
  get_filename_component(_root "${CMAKE_CURRENT_SOURCE_DIR}" DIRECTORY)
  list(APPEND _fe_SEARCH_DIRS "${_root}/.obs-sdk")
endif()

list(REMOVE_DUPLICATES _fe_SEARCH_DIRS)

find_path(obs-frontend-api_INCLUDE_DIR
  NAMES obs-frontend-api.h
  PATHS ${_fe_SEARCH_DIRS}
  PATH_SUFFIXES include include/obs-frontend-api
  DOC "Path to obs-frontend-api include directory"
)

find_file(obs-frontend-api_LIBRARY
  NAMES obs-frontend-api.lib
  PATHS ${_fe_SEARCH_DIRS}
  PATH_SUFFIXES lib
  DOC "The obs-frontend-api import library"
)

mark_as_advanced(obs-frontend-api_INCLUDE_DIR obs-frontend-api_LIBRARY)

find_package_handle_standard_args(obs-frontend-api
  REQUIRED_VARS obs-frontend-api_INCLUDE_DIR obs-frontend-api_LIBRARY
)

if(obs-frontend-api_FOUND AND NOT TARGET OBS::obs-frontend-api)
  add_library(OBS::obs-frontend-api UNKNOWN IMPORTED)
  set_target_properties(OBS::obs-frontend-api PROPERTIES
    IMPORTED_LOCATION "${obs-frontend-api_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${obs-frontend-api_INCLUDE_DIR}"
  )
endif()

set(obs-frontend-api_INCLUDE_DIRS "${obs-frontend-api_INCLUDE_DIR}")
set(obs-frontend-api_LIBRARIES "${obs-frontend-api_LIBRARY}")

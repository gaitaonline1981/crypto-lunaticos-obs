#[==[
FindLibObs
----------

Finds the libobs SDK (OBS Studio core library).

Imported Targets
^^^^^^^^^^^^^^^^

This module defines the following imported targets:

``OBS::libobs``
  The libobs library, if found.

Result Variables
^^^^^^^^^^^^^^^^

``libobs_FOUND``
  True if libobs headers and library were found.
``libobs_INCLUDE_DIRS``
  Include directories for libobs.
``libobs_LIBRARIES``
  The libobs import library.

Hints
^^^^^

Set ``OBS_SDK_DIR`` to the root of a custom OBS SDK layout.
Otherwise, the module searches relative to the project source directory.
]==]

include(FindPackageHandleStandardArgs)

set(_libobs_SEARCH_DIRS)

if(OBS_SDK_DIR)
  list(APPEND _libobs_SEARCH_DIRS "${OBS_SDK_DIR}")
endif()

if(CMAKE_SOURCE_DIR)
  list(APPEND _libobs_SEARCH_DIRS "${CMAKE_SOURCE_DIR}/.obs-sdk")
endif()

if(CMAKE_CURRENT_SOURCE_DIR)
  get_filename_component(_root "${CMAKE_CURRENT_SOURCE_DIR}" DIRECTORY)
  list(APPEND _libobs_SEARCH_DIRS "${_root}/.obs-sdk")
endif()

list(REMOVE_DUPLICATES _libobs_SEARCH_DIRS)

find_path(libobs_INCLUDE_DIR
  NAMES obs.h obs-module.h
  PATHS ${_libobs_SEARCH_DIRS}
  PATH_SUFFIXES include include/libobs
  DOC "Path to libobs include directory"
)

find_file(libobs_LIBRARY
  NAMES obs.lib libobs.lib
  PATHS ${_libobs_SEARCH_DIRS}
  PATH_SUFFIXES lib
  DOC "The libobs import library"
)

mark_as_advanced(libobs_INCLUDE_DIR libobs_LIBRARY)

find_package_handle_standard_args(libobs
  REQUIRED_VARS libobs_INCLUDE_DIR libobs_LIBRARY
)

if(libobs_FOUND AND NOT TARGET OBS::libobs)
  add_library(OBS::libobs UNKNOWN IMPORTED)
  set_target_properties(OBS::libobs PROPERTIES
    IMPORTED_LOCATION "${libobs_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${libobs_INCLUDE_DIR}"
  )
endif()

set(libobs_INCLUDE_DIRS "${libobs_INCLUDE_DIR}")
set(libobs_LIBRARIES "${libobs_LIBRARY}")

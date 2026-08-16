# Locates the CFITSIO library (libcfitsio) and exposes the CFITSIO::CFITSIO
# imported target. Prefers pkg-config, falls back to a manual search.

find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(PC_CFITSIO QUIET cfitsio)
endif()

find_path(CFITSIO_INCLUDE_DIR
    NAMES fitsio.h
    HINTS ${PC_CFITSIO_INCLUDE_DIRS}
    PATH_SUFFIXES include
)

find_library(CFITSIO_LIBRARY
    NAMES cfitsio
    HINTS ${PC_CFITSIO_LIBRARY_DIRS}
)

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(CFITSIO
    REQUIRED_VARS CFITSIO_LIBRARY CFITSIO_INCLUDE_DIR
)

if(CFITSIO_FOUND AND NOT TARGET CFITSIO::CFITSIO)
    add_library(CFITSIO::CFITSIO UNKNOWN IMPORTED)
    set_target_properties(CFITSIO::CFITSIO PROPERTIES
        IMPORTED_LOCATION "${CFITSIO_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "${CFITSIO_INCLUDE_DIR}"
    )
endif()

mark_as_advanced(CFITSIO_INCLUDE_DIR CFITSIO_LIBRARY)

cmake_minimum_required(VERSION 3.16)
project(AstroImageViewer VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")

find_package(Qt6 REQUIRED COMPONENTS Widgets)
find_package(CFITSIO REQUIRED)
find_package(ZLIB)

add_executable(AstroImageViewer
    src/main.cpp
    src/MainWindow.cpp
    src/MainWindow.h
    src/ImageData.cpp
    src/ImageData.h
    src/FitsReader.cpp
    src/FitsReader.h
    src/XisfReader.cpp
    src/XisfReader.h
    src/ImageView.cpp
    src/ImageView.h
    src/HeaderPanel.cpp
    src/HeaderPanel.h
    src/AdjustPanel.cpp
    src/AdjustPanel.h
    src/HistogramWidget.cpp
    src/HistogramWidget.h
    src/ImageProcessor.cpp
    src/ImageProcessor.h
    resources/app.qrc
)

target_link_libraries(AstroImageViewer PRIVATE
    Qt6::Widgets
    CFITSIO::CFITSIO
)

if(ZLIB_FOUND)
    target_link_libraries(AstroImageViewer PRIVATE ZLIB::ZLIB)
    target_compile_definitions(AstroImageViewer PRIVATE HAVE_ZLIB=1)
endif()

install(TARGETS AstroImageViewer RUNTIME DESTINATION bin)

install(FILES resources/astroimageviewer.desktop
    DESTINATION share/applications)

foreach(_size 16 32 48 64 128 256)
    install(FILES resources/icons/astroimageviewer_${_size}.png
        DESTINATION share/icons/hicolor/${_size}x${_size}/apps
        RENAME astroimageviewer.png)
endforeach()

# ---- CPack: Debian package ----
set(CPACK_PACKAGE_NAME "astroimageviewer")
set(CPACK_PACKAGE_VERSION_MAJOR ${PROJECT_VERSION_MAJOR})
set(CPACK_PACKAGE_VERSION_MINOR ${PROJECT_VERSION_MINOR})
set(CPACK_PACKAGE_VERSION_PATCH ${PROJECT_VERSION_PATCH})
set(CPACK_PACKAGE_CONTACT "matthew.todman@gmail.com")
set(CPACK_PACKAGE_VENDOR "AstroImageViewer")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Viewer for FITS and XISF astronomical images")
set(CPACK_PACKAGE_DESCRIPTION "AstroImageViewer is a desktop viewer for astronomical images in FITS and XISF format, with pan/zoom, non-destructive stretch and brightness/contrast adjustments, a live histogram, and a searchable header/metadata viewer.")
set(CPACK_PACKAGE_HOMEPAGE_URL "https://github.com/mtodman/AstroImageViewer")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_SOURCE_DIR}/LICENSE")

set(CPACK_GENERATOR "DEB")
set(CPACK_DEBIAN_PACKAGE_SECTION "graphics")
set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "matthew.todman@gmail.com")
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)

include(CPack)

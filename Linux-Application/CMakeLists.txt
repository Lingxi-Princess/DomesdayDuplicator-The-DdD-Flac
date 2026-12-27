cmake_minimum_required(VERSION 3.13)
project(DomesdayDuplicator)

if(WIN32)
    # Enable the Windows resource compiler so the application icon and
    # version resources from resources.rc are embedded in the executable.
    enable_language(RC)
endif()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_LIST_DIR}/cmake_modules")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Check for dependencies

# Set up AUTOMOC and some sensible defaults for runtime execution
# When using Qt 6.3, you can replace the code block below with
# qt_standard_project_setup()
set(CMAKE_AUTOMOC ON)
include(GNUInstallDirs)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets SerialPort)
find_package(LibUSB REQUIRED)

# FFmpeg's libswresample and libavutil provide the real-time downsampling
# filter used by the FLAC / 16-bit downsampled capture formats.
find_path(FFMPEG_INCLUDE_DIR NAMES libavutil/opt.h
    HINTS "${FFMPEG_ROOT}" ENV FFMPEG_ROOT)
find_library(SWRESAMPLE_LIBRARY NAMES swresample libswresample
    HINTS "${FFMPEG_ROOT}" "${FFMPEG_ROOT}/lib" ENV FFMPEG_ROOT)
find_library(AVUTIL_LIBRARY NAMES avutil libavutil
    HINTS "${FFMPEG_ROOT}" "${FFMPEG_ROOT}/lib" ENV FFMPEG_ROOT)

if(NOT FFMPEG_INCLUDE_DIR OR NOT SWRESAMPLE_LIBRARY OR NOT AVUTIL_LIBRARY)
    message(FATAL_ERROR "FFmpeg development files (libavutil + libswresample headers/libraries) were not found. "
        "Set FFMPEG_ROOT (or FFMPEG_INCLUDE_DIR, SWRESAMPLE_LIBRARY and AVUTIL_LIBRARY) to the FFmpeg shared build.")
endif()

add_subdirectory(DomesdayDuplicator)
add_subdirectory(dddconv)
add_subdirectory(dddutil)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

cmake_minimum_required(VERSION 3.25...4.2)

project(Roseplayer LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(ROSEPLAYER_STATIC_LIBCPP "Link libstdc++/libgcc statically on GNU/MinGW" OFF)
option(ROSEPLAYER_BUNDLE_RPATH "Use relative RPATH ($ORIGIN / @loader_path) for portable tarballs" ON)
option(ROSEPLAYER_FETCH_SQLITE "Fetch SQLite amalgamation if system SQLite3 is not found" ON)
option(ROSEPLAYER_FETCH_FFMPEG "Fetch FFmpeg archive from ROSEPLAYER_FFMPEG_URL if not found locally" OFF)

set(ROSEPLAYER_FFMPEG_URL "" CACHE STRING "Optional URL to a prebuilt FFmpeg archive for FetchContent")
set(ROSEPLAYER_FFMPEG_HASH "" CACHE STRING "Optional SHA256 hash for ROSEPLAYER_FFMPEG_URL")

include(GNUInstallDirs)
include(FetchContent)

# --- FTXUI ---
set(FTXUI_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(FTXUI_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(FTXUI_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(FTXUI_INSTALL OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    ftxui
    GIT_REPOSITORY https://github.com/ArthurSonzogni/FTXUI
    GIT_TAG v7.0.3
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(ftxui)

# --- TagLib ---
set(_rose_build_testing "${BUILD_TESTING}")
set(_rose_build_examples "${BUILD_EXAMPLES}")
set(_rose_build_shared_libs "${BUILD_SHARED_LIBS}")

set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    taglib
    GIT_REPOSITORY https://github.com/taglib/taglib.git
    GIT_TAG v2.0.2
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(taglib)

if(TARGET TagLib::tag)
    set(_rose_taglib_target TagLib::tag)
elseif(TARGET tag)
    set(_rose_taglib_target tag)
elseif(TARGET TagLib::TagLib)
    set(_rose_taglib_target TagLib::TagLib)
else()
    message(FATAL_ERROR "Could not find a usable TagLib CMake target")
endif()

add_library(roseplayer_taglib INTERFACE)

target_link_libraries(roseplayer_taglib
    INTERFACE
        ${_rose_taglib_target}
)

target_include_directories(roseplayer_taglib
    SYSTEM INTERFACE
        "${taglib_SOURCE_DIR}/taglib"
)

add_library(Roseplayer::TagLib ALIAS roseplayer_taglib)

# --- miniaudio ---
FetchContent_Declare(
    miniaudio
    GIT_REPOSITORY https://github.com/mackron/miniaudio.git
    GIT_TAG 0.11.22
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(miniaudio)

set(MINIAUDIO_COMPAT_DIR "${CMAKE_CURRENT_BINARY_DIR}/_deps/miniaudio-compat")
file(MAKE_DIRECTORY "${MINIAUDIO_COMPAT_DIR}/miniaudio")
file(
    WRITE
    "${MINIAUDIO_COMPAT_DIR}/miniaudio/miniaudio.h"
    "#include \"${miniaudio_SOURCE_DIR}/miniaudio.h\"\n"
)

add_library(miniaudio_headers INTERFACE)
target_include_directories(miniaudio_headers
    INTERFACE
        "${miniaudio_SOURCE_DIR}"
        "${MINIAUDIO_COMPAT_DIR}"
)

if(UNIX AND NOT APPLE)
    target_link_libraries(miniaudio_headers INTERFACE pthread m dl)
endif()

# --- SQLite3 ---
find_package(SQLite3 QUIET)
if(TARGET SQLite::SQLite3)
    set(ROSEPLAYER_SQLITE_TARGET SQLite::SQLite3)
elseif(ROSEPLAYER_FETCH_SQLITE)
    # Mirror of SQLite amalgamation (or point to your own mirror/fork if needed)
    FetchContent_Declare(
        sqlite3_amalgamation
        URL https://www.sqlite.org/2025/sqlite-amalgamation-3490100.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_MakeAvailable(sqlite3_amalgamation)

    add_library(rose_sqlite3 STATIC "${sqlite3_amalgamation_SOURCE_DIR}/sqlite3.c")
    target_include_directories(rose_sqlite3 PUBLIC "${sqlite3_amalgamation_SOURCE_DIR}")
    if(UNIX AND NOT APPLE)
        target_link_libraries(rose_sqlite3 PRIVATE pthread dl m)
    endif()
    add_library(SQLite::SQLite3 ALIAS rose_sqlite3)
    set(ROSEPLAYER_SQLITE_TARGET SQLite::SQLite3)
else()
    message(FATAL_ERROR "SQLite3 not found. Install SQLite3 or enable ROSEPLAYER_FETCH_SQLITE.")
endif()

# --- FFmpeg (PkgConfig -> Find* -> optional FetchContent archive) ---
add_library(Roseplayer::FFmpeg INTERFACE IMPORTED)

set(_ffmpeg_found FALSE)
set(_ffmpeg_components avformat avcodec avutil swresample swscale)

find_package(PkgConfig QUIET)
if(PKG_CONFIG_FOUND)
    pkg_check_modules(FFMPEG QUIET IMPORTED_TARGET ${_ffmpeg_components})
    if(FFMPEG_FOUND)
        set_target_properties(Roseplayer::FFmpeg PROPERTIES
            INTERFACE_LINK_LIBRARIES PkgConfig::FFMPEG
        )
        set(_ffmpeg_found TRUE)
    endif()
endif()

if(NOT _ffmpeg_found)
    set(_ffmpeg_inc_dirs "")
    set(_ffmpeg_libs "")
    set(_ffmpeg_all_ok TRUE)

    foreach(comp IN LISTS _ffmpeg_components)
        find_path(FFMPEG_${comp}_INCLUDE_DIR "lib${comp}/${comp}.h")
        find_library(FFMPEG_${comp}_LIBRARY NAMES ${comp})
        if(FFMPEG_${comp}_INCLUDE_DIR AND FFMPEG_${comp}_LIBRARY)
            list(APPEND _ffmpeg_inc_dirs "${FFMPEG_${comp}_INCLUDE_DIR}")
            list(APPEND _ffmpeg_libs "${FFMPEG_${comp}_LIBRARY}")
        else()
            set(_ffmpeg_all_ok FALSE)
        endif()
    endforeach()

    if(_ffmpeg_all_ok)
        list(REMOVE_DUPLICATES _ffmpeg_inc_dirs)
        set_target_properties(Roseplayer::FFmpeg PROPERTIES
            INTERFACE_INCLUDE_DIRECTORIES "${_ffmpeg_inc_dirs}"
            INTERFACE_LINK_LIBRARIES "${_ffmpeg_libs}"
        )
        set(_ffmpeg_found TRUE)
    endif()
endif()

if(NOT _ffmpeg_found AND ROSEPLAYER_FETCH_FFMPEG)
    if(ROSEPLAYER_FFMPEG_URL STREQUAL "")
        message(FATAL_ERROR
            "ROSEPLAYER_FETCH_FFMPEG is ON, but ROSEPLAYER_FFMPEG_URL is empty. "
            "Provide a prebuilt FFmpeg archive URL (e.g., BtbN/FFmpeg-Builds release)."
        )
    endif()

    if(ROSEPLAYER_FFMPEG_HASH STREQUAL "")
        FetchContent_Declare(
            ffmpeg_prebuilt
            URL "${ROSEPLAYER_FFMPEG_URL}"
            DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        )
    else()
        FetchContent_Declare(
            ffmpeg_prebuilt
            URL "${ROSEPLAYER_FFMPEG_URL}"
            URL_HASH "SHA256=${ROSEPLAYER_FFMPEG_HASH}"
            DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        )
    endif()
    FetchContent_MakeAvailable(ffmpeg_prebuilt)

    set(_ffmpeg_inc_dirs "")
    set(_ffmpeg_libs "")
    foreach(comp IN LISTS _ffmpeg_components)
        find_path(FFMPEG_FETCH_${comp}_INCLUDE_DIR
            NAMES "lib${comp}/${comp}.h"
            PATHS "${ffmpeg_prebuilt_SOURCE_DIR}/include"
            NO_DEFAULT_PATH
        )
        find_library(FFMPEG_FETCH_${comp}_LIBRARY
            NAMES ${comp}
            PATHS "${ffmpeg_prebuilt_SOURCE_DIR}/lib"
            NO_DEFAULT_PATH
        )
        if(NOT FFMPEG_FETCH_${comp}_INCLUDE_DIR OR NOT FFMPEG_FETCH_${comp}_LIBRARY)
            message(FATAL_ERROR "Fetched FFmpeg archive is missing ${comp} headers or libraries.")
        endif()
        list(APPEND _ffmpeg_inc_dirs "${FFMPEG_FETCH_${comp}_INCLUDE_DIR}")
        list(APPEND _ffmpeg_libs "${FFMPEG_FETCH_${comp}_LIBRARY}")
    endforeach()

    list(REMOVE_DUPLICATES _ffmpeg_inc_dirs)
    set_target_properties(Roseplayer::FFmpeg PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES "${_ffmpeg_inc_dirs}"
        INTERFACE_LINK_LIBRARIES "${_ffmpeg_libs}"
    )
    set(_ffmpeg_found TRUE)
endif()

if(NOT _ffmpeg_found)
    message(FATAL_ERROR
        "FFmpeg libraries not found (libavformat, libavcodec, libavutil, libswresample, libswscale). "
        "Install pkg-config + FFmpeg dev packages, pass CMAKE_PREFIX_PATH, or set "
        "-DROSEPLAYER_FETCH_FFMPEG=ON -DROSEPLAYER_FFMPEG_URL=<archive_url>."
    )
endif()

# --- Executable ---
add_executable(Roseplayer
    main.cpp
    src/Database.cpp
    src/PlaybackBackend.cpp
    src/Decoder.cpp
    src/Player.cpp
    src/MetadataReader.cpp
    src/LibraryManager.cpp
    src/PlayerUI.cpp
    src/App.cpp
    src/Bootstrap.cpp
    src/KeybindRouter.cpp
    src/SongListModel.cpp
    src/VisualizerState.cpp
    src/StringUtils.cpp
)

target_link_libraries(Roseplayer
    PRIVATE
        ftxui::component
        ftxui::dom
        ftxui::screen
        Roseplayer::TagLib
        ${ROSEPLAYER_SQLITE_TARGET}
        miniaudio_headers
        Roseplayer::FFmpeg
)

target_include_directories(Roseplayer
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
)

if(ROSEPLAYER_BUNDLE_RPATH)
    set(CMAKE_SKIP_BUILD_RPATH FALSE)
    set(CMAKE_BUILD_WITH_INSTALL_RPATH TRUE)
    if(APPLE)
        set_target_properties(Roseplayer PROPERTIES
            INSTALL_RPATH "@loader_path;@loader_path/../lib"
            BUILD_WITH_INSTALL_RPATH TRUE
        )
    elseif(UNIX)
        set_target_properties(Roseplayer PROPERTIES
            INSTALL_RPATH "$ORIGIN;$ORIGIN/../lib"
            BUILD_WITH_INSTALL_RPATH TRUE
        )
    endif()
endif()

if(ROSEPLAYER_STATIC_LIBCPP AND (CMAKE_CXX_COMPILER_ID STREQUAL "GNU"))
    target_link_options(Roseplayer PRIVATE -static-libgcc -static-libstdc++)
endif()

if(WIN32)
    target_link_libraries(Roseplayer PRIVATE Shell32)
    if(MINGW AND ROSEPLAYER_STATIC_LIBCPP)
        target_link_options(Roseplayer PRIVATE -static)
    endif()
endif()

install(TARGETS Roseplayer
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

#Please just compile ive been fixing this shit for two hours
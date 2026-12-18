cmake_minimum_required(VERSION 3.25...4.2)

project(Roseplayer LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(ROSEPLAYER_STATIC_LIBCPP "Link libstdc++/libgcc statically on GNU/MinGW" OFF)
option(ROSEPLAYER_BUNDLE_RPATH "Use relative RPATH ($ORIGIN / @loader_path) for portable tarballs" ON)

include(GNUInstallDirs)
include(FetchContent)

set(FTXUI_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(FTXUI_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(FTXUI_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(FTXUI_INSTALL OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    ftxui
    GIT_REPOSITORY https://github.com/ArthurSonzogni/FTXUI
    GIT_TAG v7.0.3
)
FetchContent_MakeAvailable(ftxui)
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    taglib
    GIT_REPOSITORY https://github.com/taglib/taglib.git
    GIT_TAG v2.0.2
)

FetchContent_MakeAvailable(taglib)

# Compatibility with TagLib target naming.
if(TARGET tag AND NOT TARGET TagLib::tag)
    add_library(TagLib::tag ALIAS tag)
endif()

if(TARGET TagLib::tag)
    message(STATUS "Using TagLib::tag")
elseif(TARGET TagLib::TagLib)
    message(STATUS "Using TagLib::TagLib")
else()
    message(FATAL_ERROR "Could not find a usable TagLib CMake target")
endif()

find_package(SQLite3 REQUIRED)
find_package(PkgConfig REQUIRED)

pkg_check_modules(FFMPEG REQUIRED IMPORTED_TARGET
    libavformat
    libavcodec
    libavutil
    libswresample
    libswscale
)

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
        TagLib::tag
        SQLite::SQLite3
        miniaudio
        PkgConfig::FFMPEG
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

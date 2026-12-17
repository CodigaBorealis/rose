cmake_minimum_required(VERSION 4.2.3)

project(Roseplayer LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

#add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
#add_link_options(-fsanitize=address)

include(FetchContent)

set(FTXUI_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(FTXUI_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(FTXUI_BUILD_DOCS OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    ftxui
    GIT_REPOSITORY https://github.com/ArthurSonzogni/FTXUI
    GIT_TAG v7.0.3
)

FetchContent_MakeAvailable(ftxui)

find_package(TagLib CONFIG REQUIRED)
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
    src/bootstrap.cpp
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

if(WIN32)
    target_link_libraries(Roseplayer PRIVATE Shell32)
endif()

target_include_directories(Roseplayer
    PRIVATE
        ${CMAKE_SOURCE_DIR}
        ${CMAKE_SOURCE_DIR}/..
)

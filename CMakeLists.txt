
cmake_minimum_required(VERSION 4.2.3)

project(Roseplayer LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(ftxui CONFIG REQUIRED)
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
)

target_link_libraries(Roseplayer
    PRIVATE


        ftxui::screen
        ftxui::dom
        ftxui::component

        TagLib::tag

        SQLite::SQLite3

        miniaudio

        PkgConfig::FFMPEG
)

target_include_directories(Roseplayer
    PRIVATE
        ${CMAKE_SOURCE_DIR}
)

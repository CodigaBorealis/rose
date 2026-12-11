#pragma once
#include "roseplayer/Database/Database.hpp"
#include "roseplayer/Player/LibraryManager.hpp"
#include "roseplayer/Player/PlaybackBackend.hpp"

namespace Rose{

    class Player{

        public:

        constexpr explicit Player(std::filesystem::path musicFolder)
            :
            database(std::move(musicFolder) / "library.sql"),
            libraryManager(database)
            {}

        
        private:

        Database database;
        LibraryManager libraryManager;
        PlaybackBackend backend;
    };
}
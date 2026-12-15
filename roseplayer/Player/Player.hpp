#pragma once
#include "roseplayer/Core/Types.hpp"
#include "roseplayer/Database/Database.hpp"
#include "roseplayer/Player/LibraryManager.hpp"
#include "roseplayer/Player/PlaybackBackend.hpp"
#include <condition_variable>
#include <mutex>
#include <stop_token>
#include <thread>
#include <deque>

namespace Rose{

    class Player{

        public:

        explicit Player(std::filesystem::path musicFolder)
            :
            database(std::move(musicFolder) / "library.sql"),
            libraryManager(database)
            {}

        void play(SongID song, std::size_t version = 0);
        void pause();
        void resume();
        void stop();

        private:

        enum class PlayerCommandType{

            Play,
            Pause,
            Resume,
            Stop
        };

        struct PlayerCommand{

            PlayerCommandType type;
            std::filesystem::path filepath;
        };

        void queue(PlayerCommand command);

        void workerLoop(std::stop_token stopToken);

        Database database;
        LibraryManager libraryManager;
        PlaybackBackend backend;

        std::mutex mutex;
        std::condition_variable_any condition;
        std::deque<PlayerCommand> commands;

        std::jthread worker;
    };
}
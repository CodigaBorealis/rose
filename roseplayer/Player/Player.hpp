#pragma once
#include "roseplayer/Core/Types.hpp"
#include "roseplayer/Database/Database.hpp"
#include "roseplayer/Player/LibraryManager.hpp"
#include "roseplayer/Player/PlaybackBackend.hpp"
#include "roseplayer/Player/Decoder.hpp"
#include <condition_variable>
#include <mutex>
#include <stop_token>
#include <thread>
#include <deque>

namespace Rose{

    class Player{

        public:

        Player& operator=(const Player&) = delete;
        Player& operator=(Player&&) = delete;

        Player(const Player&) = delete;
        Player(Player&&) = delete;

        explicit Player(std::filesystem::path musicFolder)
            :
            database(std::move(musicFolder) / "library.sql"),
            libraryManager(database),
            worker([this](std::stop_token stopToken){workerLoop(stopToken);})
            {
                
                
            }

        void play(SongID song, std::size_t version = 0);
        void play(std::filesystem::path file);

        void pause();
        void resume();
        void stop();

        PlaybackInfo info();
        void update();

        void increaseVolume(float ammount);
        void decreaseVolume(float ammount);

        void increasePitch(float ammount);
        void decreasePitch(float ammount);
        void resetPitch();

        void panLeft(float ammount);
        void panRight(float ammount);
        void resetPan();
        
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
        Decoder decoder;
        PlaybackBackend backend;

        std::mutex mutex;
        std::condition_variable_any condition;
        std::deque<PlayerCommand> commands;

        std::jthread worker;
    };
}
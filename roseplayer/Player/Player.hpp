#pragma once
#include "roseplayer/Core/Types.hpp"
#include "roseplayer/Database/Database.hpp"
#include "roseplayer/Player/LibraryManager.hpp"
#include "roseplayer/Player/PlaybackBackend.hpp"
#include "roseplayer/Player/Decoder.hpp"
#include <condition_variable>
#include <mutex>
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
            db(std::move(musicFolder) / "library.sql"),
            libraryManager(db)
            {
                worker = std::thread(&Player::workerLoop, this);
            }

        ~Player(){

            shutdown();
        }

        void playTrack(SongID id, std::size_t version = 0);
        void pause();
        void resume();
        void stop();

        void requestShutdown();
        void join();
        void shutdown();

        PlaybackInfo info() const;

        void increaseVolume(float ammount);
        void decreaseVolume(float ammount);

        void increasePitch(float ammount);
        void decreasePitch(float ammount);
        void resetPitch();

        void panLeft(float ammount);
        void panRight(float ammount);
        void resetPan();

        Database& database() noexcept{return db;}
        const Database& database() const noexcept{return db; }
        LibraryManager& library() noexcept{return libraryManager;}
        const LibraryManager& library() const noexcept {return libraryManager;}

        private:

        enum class PlayerCommandType{

            Play,
            Pause,
            Resume,
            Stop,
            IncreaseVolume,
            DecreaseVolume,
            SetVolume,
            IncreasePitch,
            DecreasePitch,
            SetPitch,
            PanLeft,
            PanRight,
            SetPan
        };

        struct PlayerCommand{

            PlayerCommandType type;
            std::filesystem::path filepath;
            float value{0.0f};
        };

        void queue(PlayerCommand command);

        void workerLoop();

        Database db;
        LibraryManager libraryManager;
        Decoder decoder;
        PlaybackBackend backend;

        std::mutex mutex;
        mutable std::mutex infoMutex;
        std::mutex lifecycleMutex;
        std::condition_variable condition;

        std::deque<PlayerCommand> commands;
        bool shuttingDown{false};
        PlaybackInfo playbackInfo{};

        std::thread worker;
    };
}
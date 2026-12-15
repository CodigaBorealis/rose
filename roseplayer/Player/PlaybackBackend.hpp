#pragma once
#include "roseplayer/Core/Types.hpp"
#include <chrono>
#include <memory>
#include <filesystem>

namespace Rose{
    
    class PlaybackBackend{

        public:

        enum class PlaybackStatus{

            Stopped,
            Stopping,
            Playing,
            Pausing,
            Paused,

        };

        struct PlaybackInfo{

            PlaybackStatus status{PlaybackStatus::Stopped};

            std::chrono::milliseconds position{};
            std::chrono::milliseconds duration{};

            float volume{1.0f};
            float pitch{1.0f};
            float pan{0.0f};
        };

        PlaybackBackend(const PlaybackBackend&) = delete;
        PlaybackBackend& operator=(const PlaybackBackend&) = delete;
        PlaybackBackend(PlaybackBackend&&) noexcept = delete;
        PlaybackBackend& operator=(PlaybackBackend&&) noexcept = delete;

        PlaybackBackend();
        ~PlaybackBackend();

        void playTrack(const std::filesystem::path& filepath);
    
        void setVolume(float volume);
        void setPitch(float pitch);
        void setPan(float pan);

        void pauseCurrent();
        void unpauseCurrent();
        void stopCurrent();
        void loopCurrent();
        void stopLoopingCurrent();

        PlaybackInfo getPlaybackInfo() const;

        void update();

        private:

        struct Impl;
        
        std::unique_ptr<Impl> impl;
    };
}
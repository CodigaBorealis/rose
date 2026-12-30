#pragma once
#include "roseplayer/Core/Types.hpp"
#include <cstddef>
#include <memory>
#include <vector>

namespace Rose{

    struct Decoder;

    class PlaybackBackend{

        public:

        PlaybackBackend(const PlaybackBackend&) = delete;
        PlaybackBackend& operator=(const PlaybackBackend&) = delete;
        PlaybackBackend(PlaybackBackend&&) noexcept = delete;
        PlaybackBackend& operator=(PlaybackBackend&&) noexcept = delete;

        PlaybackBackend();
        ~PlaybackBackend();

        void playTrack(Decoder& decoder);
    
        void setVolume(float volume);
        void setPitch(float pitch);
        void setPan(float pan);

        void pauseCurrent();
        void unpauseCurrent();
        void stopCurrent();
        void loopCurrent();
        void stopLoopingCurrent();

        void releaseCurrentSound();

        float getVolume() const noexcept;
        float getPan() const noexcept;
        float getPitch() const noexcept;

        void seek(float position);

        PlaybackInfo getPlaybackInfo() const;

        void update();

        bool isCurrentTrack(const std::filesystem::path& file) const;
        
        std::vector<float> consumePcmFrames(std::size_t maxSamples);
        
        private:

        struct Impl;
        
        std::unique_ptr<Impl> impl;
    };
}
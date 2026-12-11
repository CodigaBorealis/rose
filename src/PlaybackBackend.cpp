#include "roseplayer/Player/PlaybackBackend.hpp"
#include <stdexcept>
#define MINIAUDIO_IMPLEMENTATION
#include <miniaudio/miniaudio.h>
namespace Rose{

    struct PlaybackBackend::Impl{

        enum class RepeatMode{

            None,
            All,
            One

        };

        enum class PlaybackOrder{

            Sequential,
            Shuffle

        };

        struct PlaybackQueue{

            std::vector<SongID> tracks{};
            std::size_t currentIndex{0};

        };

        struct PlaybackState{

            RepeatMode repeatMode{RepeatMode::None};
            PlaybackOrder order{PlaybackOrder::Sequential};
            PlaybackStatus status{PlaybackStatus::Stopped};

            std::chrono::milliseconds position{};

            float volume{1.0f};
            float pitch{1.0f};
            float pan{0.0f};

        };
        Impl(){

            if(ma_engine_init(nullptr, &engine) != MA_SUCCESS) throw std::runtime_error("Could not initialize the audio engine\n");
        }
        
        ~Impl(){

            if(soundInitialized) ma_sound_uninit(&currentSound);
            ma_engine_uninit(&engine);
        }

        ma_engine engine{};
        ma_sound currentSound{};
        PlaybackQueue queue{};
        PlaybackState state{};
        bool soundInitialized{false};

    };

    PlaybackBackend::PlaybackBackend()
        :
        impl(std::make_unique<Impl>())
        {}

    PlaybackBackend::~PlaybackBackend() = default;

    bool PlaybackBackend::playTrack(const std::filesystem::path& filepath){


    }
    
    void PlaybackBackend::setVolume(float volume){


    }

    void PlaybackBackend::setPitch(float pitch){


    }

    void PlaybackBackend::setPan(float pan){


    }


    void PlaybackBackend::pauseCurrent(){


    }

    void PlaybackBackend::stopCurrent(){

    }

    PlaybackBackend::PlaybackInfo PlaybackBackend::getPlaybackInfo() const{


    };

}
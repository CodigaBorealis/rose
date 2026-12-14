#include "roseplayer/Player/PlaybackBackend.hpp"
#include <algorithm>
#include <chrono>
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

        if(impl->soundInitialized){

            ma_sound_uninit(&impl->currentSound);
            impl->soundInitialized = false;
        }

        if(ma_sound_init_from_file(&impl->engine, filepath.c_str(), 0, nullptr, nullptr, &impl->currentSound) != ma_result::MA_SUCCESS) return false;

        impl->soundInitialized = true;

        //ma_sound_set_fade_in_milliseconds(&impl->currentSound, 0.0f, impl->state.volume, 300);

        return ma_sound_start(&impl->currentSound) == ma_result::MA_SUCCESS;
    }
    
    void PlaybackBackend::setVolume(float volume){

        float clamped = std::clamp(volume, 0.0f, 1.0f);
        
        impl->state.volume = clamped;

        ma_sound_set_volume(&impl->currentSound, clamped);
    }

    void PlaybackBackend::setPitch(float pitch){
        
        impl->state.pitch = pitch;

        ma_sound_set_pitch(&impl->currentSound, pitch);
    }

    void PlaybackBackend::setPan(float pan){

        impl->state.pan = pan;

        ma_sound_set_pan(&impl->currentSound, pan);
    }


    void PlaybackBackend::pauseCurrent(){

        if(!impl->soundInitialized) return;

        //ma_sound_set_fade_in_milliseconds(&impl->currentSound, -1.0f, 0.0f, 1000);
        
        ma_sound_stop(&impl->currentSound);
    }

    void PlaybackBackend::unpauseCurrent(){

        if(!impl->soundInitialized) return;
        //ma_sound_set_fade_in_milliseconds(&impl->currentSound, 0.0f, impl->state.volume, 300);

        ma_sound_start(&impl->currentSound);
    }

    void PlaybackBackend::stopCurrent(){

        if(!impl->soundInitialized) return;

        //ma_sound_set_fade_in_milliseconds(&impl->currentSound, -1.0f, 0.0f, 1000);

        ma_sound_seek_to_pcm_frame(&impl->currentSound, 0);
    }

    void PlaybackBackend::loopCurrent(){

        ma_sound_set_looping(&impl->currentSound, MA_TRUE);
    }

    void PlaybackBackend::stopLoopingCurrent(){

        ma_sound_set_looping(&impl->currentSound, MA_FALSE);

    }

    PlaybackBackend::PlaybackInfo PlaybackBackend::getPlaybackInfo() const{

        float positionSeconds{0.0f};
        float durationSeconds{0.0f};

        if(impl->soundInitialized){

            ma_sound_get_cursor_in_seconds(&impl->currentSound, &positionSeconds);
            ma_sound_get_length_in_seconds(&impl->currentSound, &durationSeconds);
        }

        return{
            
            .status = impl->state.status,
            .position = std::chrono::milliseconds(static_cast<std::int64_t>(positionSeconds * 1000.0)),
            .duration = std::chrono::milliseconds(static_cast<std::int64_t>(durationSeconds * 1000.0)),
            .volume = ma_sound_get_volume(&impl->currentSound),
            .pitch = ma_sound_get_pitch(&impl->currentSound),
            .pan = ma_sound_get_pan(&impl->currentSound)
        };
    }

}
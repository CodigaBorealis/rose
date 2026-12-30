#include "roseplayer/Player/PlaybackBackend.hpp"
#include "roseplayer/Core/Types.hpp"
#include "roseplayer/Player/Decoder.hpp"
#include "roseplayer/Player/RingBuffer.hpp"
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <stdexcept>
#include <vector>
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

        enum class PendingAction{

            None,
            Pause,
            Stop,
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

            std::filesystem::path currentSoundPath{};

        };

        Impl(){

        meterTap->ring = &pcmRing;
        meterTap->engine = &engine;

        ma_engine_config engineConfig = ma_engine_config_init();

        engineConfig.pProcessUserData = meterTap.get();

        engineConfig.onProcess = [](void* pUserData, float* pFramesOut, ma_uint64 frameCount){

            auto* tap = static_cast<MeterTap*>(pUserData);

            if(!tap || !tap->active.load(std::memory_order_acquire) || !tap->ring || !pFramesOut) return;
    
            const ma_uint32 channels = (tap->engine != nullptr) ? ma_engine_get_channels(tap->engine) : 2;

            const std::size_t totalSamples = static_cast<std::size_t>(frameCount) * channels;

            tap->ring->push(pFramesOut, totalSamples);
        };

        if(ma_engine_init(&engineConfig, &engine) != MA_SUCCESS) throw std::runtime_error("Could not initialize the audio engine\n");
        
    }
        
        ~Impl(){

            if(meterTap) meterTap->active.store(false, std::memory_order_release);
            
            if(soundInitialized) ma_sound_uninit(&currentSound);
            
            ma_engine_uninit(&engine);
        }

        ma_engine engine{};
        ma_sound currentSound{};
        PlaybackQueue queue{};
        PlaybackState state{};
        PendingAction pendingAction{PendingAction::None};
        std::chrono::steady_clock::time_point actionDeadline{};
        bool soundInitialized{false};

        struct MeterTap{
            
            PCM::RingBuffer<32768>* ring{nullptr};
            ma_engine* engine{nullptr};
            std::atomic<bool> active{true};
        };

        std::shared_ptr<MeterTap> meterTap = std::make_shared<MeterTap>();
        PCM::RingBuffer<32768> pcmRing;
    };

    PlaybackBackend::PlaybackBackend()
        :
        impl(std::make_unique<Impl>())
        {}

    PlaybackBackend::~PlaybackBackend() = default;

    bool PlaybackBackend::isCurrentTrack(const std::filesystem::path& file) const{

        if(!impl->soundInitialized) return false;

        const auto requested = std::filesystem::weakly_canonical(file);

        const auto current = std::filesystem::weakly_canonical(impl->state.currentSoundPath);

        return current == requested;
    }
    
    void PlaybackBackend::playTrack(Decoder& decoder){

        if(!decoder.isOpen()) throw std::runtime_error("DECODER IS NOT OPEN");
            
        const auto requested = std::filesystem::weakly_canonical(decoder.lastFile());

        if(impl->soundInitialized && isCurrentTrack(requested)) return;
        
        if(impl->soundInitialized) releaseCurrentSound();

        ma_data_source* dataSource = decoder.dataSource();
        
        if(!dataSource) throw std::runtime_error("DECODER DATA SOURCE IS NULL");
            
        const ma_result result = ma_sound_init_from_data_source(&impl->engine, dataSource, 0, nullptr, &impl->currentSound);

        if(result != MA_SUCCESS) throw std::runtime_error("FAILED TO INITIALIZE AUDIO FROM DATA SOURCE: " + std::string{ma_result_description(result)});
    
        impl->soundInitialized = true;
        impl->state.status = PlaybackStatus::Playing;
        impl->state.currentSoundPath = requested;

        ma_sound_set_fade_in_milliseconds(&impl->currentSound, 0.0f, impl->state.volume, 300);
        ma_sound_start(&impl->currentSound);

        setVolume(impl->state.volume);
        setPitch(impl->state.pitch);
        setPan(impl->state.pan);    
    }
    
    void PlaybackBackend::setVolume(float volume){

        if(!impl->soundInitialized) return;

        float clamped = std::clamp(volume, 0.0f, 1.0f);
        
        impl->state.volume = clamped;

        ma_sound_set_volume(&impl->currentSound, clamped);
    }

    void PlaybackBackend::setPitch(float pitch){

        if(!impl->soundInitialized) return;

        float clamped = std::clamp(pitch, 0.1f, 2.0f);

        impl->state.pitch = clamped;

        ma_sound_set_pitch(&impl->currentSound, clamped);
    }

    void PlaybackBackend::setPan(float pan){
        
        if(!impl->soundInitialized) return;

        float clamped = std::clamp(pan, -1.0f, 1.0f);

        impl->state.pan = clamped;

        ma_sound_set_pan(&impl->currentSound, clamped);
    }


    void PlaybackBackend::pauseCurrent(){

        if(!impl->soundInitialized) return;

        if(impl->state.status == PlaybackStatus::Paused || impl->state.status == PlaybackStatus::Pausing) return;

        constexpr auto fadeDuration = std::chrono::milliseconds{300};

        ma_sound_set_fade_in_milliseconds(&impl->currentSound, -1.0f, 0.0f, static_cast<ma_uint64>(fadeDuration.count()));
        
        impl->pendingAction = Impl::PendingAction::Pause;

        impl->actionDeadline = std::chrono::steady_clock::now() + fadeDuration;

        impl->state.status = PlaybackStatus::Pausing;

    }

    void PlaybackBackend::unpauseCurrent(){

        if(!impl->soundInitialized) return;
        
        if(impl->state.status != PlaybackStatus::Paused && impl->state.status != PlaybackStatus::Pausing) return;
        
        impl->pendingAction = Impl::PendingAction::None;

        ma_sound_set_fade_in_milliseconds(&impl->currentSound, -1.0f, impl->state.volume, 300);

        ma_sound_start(&impl->currentSound);

        impl->state.status = PlaybackStatus::Playing;
    }

    void PlaybackBackend::stopCurrent(){

        if(!impl->soundInitialized) return;

        constexpr auto fadeDuration = std::chrono::milliseconds{300};

        ma_sound_set_fade_in_milliseconds(&impl->currentSound, -1.0f, 0.0f, static_cast<ma_uint64>(fadeDuration.count()));

        impl->pendingAction = Impl::PendingAction::Stop;

        impl->actionDeadline = std::chrono::steady_clock::now() + fadeDuration;

        impl->state.status = PlaybackStatus::Stopping;

    }

    void PlaybackBackend::loopCurrent(){

        if(!impl->soundInitialized) return;

        ma_sound_set_looping(&impl->currentSound, MA_TRUE);
        
        impl->state.repeatMode = Impl::RepeatMode::One;

    }

    void PlaybackBackend::stopLoopingCurrent(){

        if(!impl->soundInitialized) return;

        ma_sound_set_looping(&impl->currentSound, MA_FALSE);
        impl->state.repeatMode = Impl::RepeatMode::None;

    }

    PlaybackInfo PlaybackBackend::getPlaybackInfo() const{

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
            .volume = impl->state.volume,
            .pitch = impl->state.pitch,
            .pan = impl->state.pan        
        };
    }

    void PlaybackBackend::update(){

        if(!impl->soundInitialized) return;

        if(impl->pendingAction == Impl::PendingAction::None) return;

        if(std::chrono::steady_clock::now() < impl->actionDeadline) return;

        switch(impl->pendingAction){

            case Impl::PendingAction::Pause:
                
                ma_sound_stop(&impl->currentSound);

                impl->state.status = PlaybackStatus::Paused;

                break;

            case Impl::PendingAction::Stop:

                releaseCurrentSound();

                break;

            default:

                break;
        }

        impl->pendingAction = Impl::PendingAction::None;
    }

    void PlaybackBackend::releaseCurrentSound(){

        if(!impl->soundInitialized) return;

        ma_sound_stop(&impl->currentSound);

        ma_sound_uninit(&impl->currentSound);

        impl->soundInitialized = false;

        impl->state.status = PlaybackStatus::Stopped;
        impl->state.position = std::chrono::milliseconds{0};
        impl->state.currentSoundPath.clear();
    }

    float PlaybackBackend::getVolume() const noexcept{

        if(!impl->soundInitialized) return 0;

        return ma_sound_get_volume(&impl->currentSound);
    }

    float PlaybackBackend::getPan() const noexcept{

        if(!impl->soundInitialized) return 0;

        return ma_sound_get_pan(&impl->currentSound);
    }

    float PlaybackBackend::getPitch() const noexcept{

        if(!impl->soundInitialized) return 0;

        return ma_sound_get_pitch(&impl->currentSound);
    }

    void PlaybackBackend::seek(float position){

        if(!impl->soundInitialized) return;

        ma_sound_seek_to_second(&impl->currentSound, position);
    }

    std::vector<float> PlaybackBackend::consumePcmFrames(std::size_t maxSamples){

        return impl->pcmRing.populateCopy(maxSamples);
    }
}
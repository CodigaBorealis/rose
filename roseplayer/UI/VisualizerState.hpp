#pragma once
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <ftxui/dom/elements.hpp>

namespace Rose::UI{

    //Higher counts provide finer temporal detail but increase processing and rendering costs.
    static constexpr std::size_t BAND_COUNT = 128;
    //Controls how bouncy the bars are
    static constexpr float ATTACK_TIME = 0.012f;
    static constexpr float RELEASE_TIME = 0.075f;
    //Controls how quickly the normalization peak decays
    static constexpr float PEAK_TIME = 0.250f;
    //Controls the relative scaling of the bars
    static constexpr float MIN_PEAK = 0.1f;//higher = higher emphasis on quiet sounds
    static constexpr float MAX_PEAK = 2.0f;//higher = less emphasis on loud sounds

    static constexpr float MIN_HEIGHT = 0.015f;//minimum height the bands should be
    static constexpr float MAX_HEIGHT = 1.0f;//maximum heights the bands should be

    static constexpr float NOISE_THRESHOLD = 0.0001f;

    struct VisualizerState{  

        struct Normalizer{
            
            std::array<float, BAND_COUNT> env{};
            std::array<float, BAND_COUNT> peak{};
            std::array<float, BAND_COUNT> output{};
            
            
            void step(float rawBand, std::size_t index, bool active,   float attack, float release, float peakDecay) noexcept;
        };   

        //So the visualizer isnt tied to the fps
        static constexpr float timeConstant(float dt, float tau) noexcept{

            return std::exp(-dt / tau);
        }

        std::array<std::atomic<float>, BAND_COUNT> bands{};
        Normalizer normalizer{};
        std::chrono::steady_clock::time_point lastRender = std::chrono::steady_clock::now();

        void updateFromPCM(const std::vector<float>& pcm);

        void setBand(std::size_t x, float value) noexcept;

        float getBand(std::size_t x) const noexcept;    
        
        ftxui::Element render(bool active);        
    };


}
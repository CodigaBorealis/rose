#pragma once
#include <array>
#include <atomic>
#include <chrono>
#include <ftxui/dom/elements.hpp>

namespace Rose::UI{

    static constexpr std::size_t BAND_COUNT = 256;
    static constexpr float ATTACK = 0.65f;
    static constexpr float RELEASE = 0.88f;
    static constexpr float PEAK_DECAY = 0.995f;
    static constexpr float MIN_PEAK = 0.15f;
    static float DELTA{0};

    struct VisualizerState{  

        struct Normalizer{

            std::array<float, BAND_COUNT> env{};
            std::array<float, BAND_COUNT> peak{};
            std::array<float, BAND_COUNT> output{};
            
            
            void step(float rawBand, std::size_t index, bool active) noexcept;
        };    

        std::array<std::atomic<float>, BAND_COUNT> bands{};
        std::array<float, BAND_COUNT> smoothed{};
        Normalizer normalizer{};
        std::chrono::steady_clock::time_point lastUpdate = std::chrono::steady_clock::now();

        void updateFromPCM(const std::vector<float>& pcm);

        void setBand(std::size_t x, float value) noexcept;

        float getBand(std::size_t x) const noexcept;    
        
        ftxui::Element render(bool active);

        

    };


}
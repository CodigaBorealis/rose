#include "roseplayer/UI/VisualizerState.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <ftxui/dom/elements.hpp>

namespace Rose::UI{
    //Normalize the samples
    void VisualizerState::Normalizer::step(float rawBand, std::size_t index, bool active, float attack, float release, float peakDecay) noexcept{

        const float input = active ? std::clamp(rawBand, 0.0f, 1.0f) : 0.0f;

        const float coefficient = input > env[index] ? attack : release;

        env[index] = std::lerp(env[index], input, coefficient);

        peak[index] = std::clamp(std::max(env[index], peak[index] * peakDecay), MIN_PEAK, MAX_PEAK);

        const float normalized = std::clamp(env[index] / peak[index], 0.0f, 1.0f);

        output[index] = env[index] < NOISE_THRESHOLD ? 0.0f : std::clamp(std::sqrt(normalized), MIN_HEIGHT, MAX_HEIGHT);
    }

    void VisualizerState::setBand(std::size_t x, float value) noexcept{

        bands[x].store(std::clamp(value, 0.0f, 1.0f),std::memory_order_relaxed);
    }

    float VisualizerState::getBand(std::size_t x) const noexcept{

        return bands[x].load(std::memory_order_relaxed);
    }

    void VisualizerState::updateFromPCM(const std::vector<float>& pcm){

        if(pcm.empty()){

            for(std::size_t band = 0; band < BAND_COUNT; ++band){

                setBand(band, 0.0f);
            }

            return;
        }

        for(std::size_t band = 0; band < BAND_COUNT; ++band){

            const std::size_t start = band * pcm.size() / BAND_COUNT;

            const std::size_t end = (band + 1) * pcm.size() / BAND_COUNT;

            float sumSquared = 0.0f;

            for(std::size_t x = start; x < end; ++x){

                sumSquared += pcm[x] * pcm[x];
            }

            const float rms = std::sqrt(sumSquared / static_cast<float>(end - start));

            setBand(band, rms);
        }
    }
//Must be called from the UI thread
    ftxui::Element VisualizerState::render(bool active){
        
        if(!active) normalizer = Normalizer{};

        const auto now = std::chrono::steady_clock::now();

        float dt = std::chrono::duration<float>(now - lastRender).count();

        lastRender = now;

        dt = std::clamp(dt, 0.0f, 0.1f);

        const float attack = 1.0f - std::exp(-dt / ATTACK_TIME);
        const float release = 1.0f - std::exp(-dt / RELEASE_TIME);
        const float peakDecay = std::exp(-dt / PEAK_TIME);

        ftxui::Elements bars{};

        bars.reserve(BAND_COUNT * 2);

        for(std::size_t band = 0; band < BAND_COUNT; ++band){

            const float raw = active ? bands[band].load(std::memory_order_relaxed) : 0.0f;

            normalizer.step(raw, band, active, attack, release, peakDecay);

            const float v = normalizer.output[band];

            bars.push_back(ftxui::gaugeUp(v) | ftxui::size(ftxui::WIDTH, ftxui::EQUAL, 12) | ftxui::yflex);

            if(band != BAND_COUNT - 1) bars.push_back(ftxui::text(" "));//band gap, might make configurable later
        }

        return ftxui::hbox(std::move(bars)) | ftxui::flex;
    }
}
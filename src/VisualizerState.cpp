#include "roseplayer/UI/VisualizerState.hpp"
#include <algorithm>
#include <cmath>
#include <ftxui/dom/elements.hpp>

namespace Rose::UI{

    void VisualizerState::Normalizer::step(float rawBand, std::size_t index, bool active) noexcept{

        const float input = active ? rawBand : 0.0f;

        if(input > env[index]){

            env[index] = std::lerp(env[index], input, ATTACK);

        }else{

            env[index] *= RELEASE;

            if(env[index] <= 0.0005f) env[index] = 0.0f;
        }

        if(env[index] > peak[index]){

            peak[index] = env[index];

        }else{

            peak[index] = std::max(MIN_PEAK, peak[index] * PEAK_DECAY);
        }

        const float normalized = std::clamp(env[index] / peak[index], 0.0f, 1.0f);

        output[index] = std::sqrt(normalized);

        if(output[index] < 0.0005f) output[index] = 0.0f;
    }

    void VisualizerState::setBand(std::size_t x, float value) noexcept{

        bands[x].store(std::clamp(value, 0.0f, 1.0f),std::memory_order_relaxed);
    }

    float VisualizerState::getBand(std::size_t x) const noexcept{

        return bands[x].load(std::memory_order_relaxed);
    }

    void VisualizerState::updateFromPCM(const std::vector<float>& pcm){

        const auto now = std::chrono::steady_clock::now();
                
        const float deltaTime = std::chrono::duration<float>(now - lastUpdate).count();

        lastUpdate = now;

        if(pcm.empty()){

            for(std::size_t band = 0; band < BAND_COUNT; ++band){

                smoothed[band] *= 0.85f;

                setBand(band, smoothed[band]);
            }

            return;
        }

        for(std::size_t band = 0; band < BAND_COUNT; ++band){

            const std::size_t start = band * pcm.size() / BAND_COUNT;
            const std::size_t end = (band + 1) * pcm.size() / BAND_COUNT;

            if(start >= pcm.size()){

                smoothed[band] *= 0.85f;

                setBand(band, smoothed[band]);

                continue;
            }

            float sumSquared = 0.0f;

            for(std::size_t x = start; x < end; ++x){

                sumSquared += pcm[x] * pcm[x];
            }

            const float rms = std::sqrt(sumSquared / static_cast<float>(end - start));

            const float tau = (rms > smoothed[band]) ? ATTACK : RELEASE;

            const float alpha = 1.0f - std::exp(-deltaTime / tau);

            smoothed[band] += alpha * (rms - smoothed[band]);

            setBand(band, smoothed[band]);
        }
    }

    ftxui::Element VisualizerState::render(bool active){

        if(!active) normalizer = Normalizer{};

        ftxui::Elements bars{};

        bars.reserve(BAND_COUNT);

        for(std::size_t x = 0; x < BAND_COUNT; x ++){

            const float raw = active ? bands[x].load(std::memory_order_relaxed) : 0.0f;

            normalizer.step(raw, x , active);

            const float v = std::clamp(normalizer.output[x], 0.0f, 1.0f);

            auto topHalf = ftxui::gaugeUp(v) | ftxui::yflex;
            auto bottomHalf = ftxui::gaugeDown(v) | ftxui::yflex;

            auto bandColumn = ftxui::vbox({
                std::move(topHalf),
                std::move(bottomHalf),
            }) | ftxui::xflex;
            
            bars.push_back(ftxui::gauge(std::clamp(normalizer.output[x], 0.0f, 1.0f)) | ftxui::flex);
        }

        return ftxui::hbox(std::move(bars)) | ftxui::center | ftxui::flex;
    }
}
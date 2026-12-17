#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <vector>

namespace Rose::PCM{

    template<std::size_t Capacity>

    class RingBuffer{

        static_assert((Capacity & (Capacity - 1)) == 0, "Capacity must be a power of 2");

        public:

        void push(const float* samples, std::size_t count) noexcept{

            std::size_t write = writeIndex.load(std::memory_order::relaxed);

            const std::size_t read = readIndex.load(std::memory_order_acquire);

            const std::size_t used = write - read;

            const std::size_t freeSpace = (used < Capacity) ? (Capacity - used) : 0;

            if (count > freeSpace) count = freeSpace;
            
            for(std::size_t x = 0; x < count ; x ++){

                buffer[(write + x) & (Capacity - 1)] = samples[x];
            }

            writeIndex.store(write + count, std::memory_order_release);
        }   

        std::vector<float> populateCopy(std::size_t maxSamples){

            const std::size_t write = writeIndex.load(std::memory_order_acquire);

            std::size_t read = readIndex.load(std::memory_order_relaxed);

            const std::size_t available = write - read;
            
            const std::size_t toRead = std::min(maxSamples, available);

            std::vector<float> out(toRead);

            for(std::size_t x = 0; x < toRead; x ++){

                out[x] = buffer[(read + x) & (Capacity - 1)];
            }

            readIndex.store(read + toRead, std::memory_order_release);

            return out;
        }

        private:

        std::array<float, Capacity> buffer{};
        alignas(64) std::atomic<std::size_t> writeIndex{0};
        alignas(64) std::atomic<std::size_t> readIndex{0};
    };
}
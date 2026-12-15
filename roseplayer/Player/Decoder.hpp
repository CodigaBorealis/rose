#pragma once
#include <filesystem>
#include <memory>


namespace Rose{

    class Decoder{

        public:

        bool open(std::filesystem::path file);
        bool isOpen() const noexcept;
        void close();
        void* dataSource() noexcept;//should be casted to ma_data_source*

        const std::filesystem::path& lastFile() const;
        
        Decoder();

        ~Decoder();

        private:

        struct AudioSpec{

            int sampleRate{48000};
            int channels{2};
        };

        struct Impl;

        std::unique_ptr<Impl> impl;
    };

}
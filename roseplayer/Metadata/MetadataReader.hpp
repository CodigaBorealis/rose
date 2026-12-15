#pragma once
#include <string>
#include <cstdint>
#include <chrono>
#include <optional>
#include <filesystem>

namespace Rose::Metadata{

    struct ExtractedMetadata{

        std::string title{};
        std::string artist{};
        std::string album{};
        std::string genre{};
        std::uint32_t trackNumber{0};
        std::chrono::milliseconds duration{0};

    };

    std::optional<ExtractedMetadata> getMetadata(const std::filesystem::path& file);

}
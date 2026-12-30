#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <filesystem>
#include <chrono>
#include <vector>
#include <functional>

namespace Rose{

    struct SongID{

        std::uint64_t id{0};
        auto operator<=>(const SongID&) const = default;
    };

    struct PlaylistID{

        std::uint64_t id{0};
        auto operator<=>(const PlaylistID&) const = default;
    };

    struct ArtistID{

        std::uint64_t id{0};
        auto operator<=>(const ArtistID&) const = default;

    };

   struct AlbumID{

        std::uint64_t id{0};
        auto operator<=>(const AlbumID&) const = default;
    };

    struct GenreID{

        std::uint64_t id{0};
        auto operator<=>(const GenreID&) const = default;
    };


    struct ArtworkID{

        std::uint64_t id{0};
        auto operator<=>(const ArtworkID&) const = default;
    };

    struct AudioFileID{
        
        std::uint64_t id{0};
        auto operator<=>(const AudioFileID&) const = default;

    };

    struct AudioProperties{

        std::string codec{};
        std::string container{};
        std::uint32_t bitrate{};
        std::uint32_t sampleRate{};
        std::uint16_t channels{};
        std::uint16_t bitsPerSample{};
        bool isLossless{false};
        bool isVariableBitrate{false};
    };

    struct AudioFile{
        
        AudioFileID id{};
        SongID song{};
        std::filesystem::path path{};
        AudioProperties properties{};
        std::uintmax_t fileSize{};
        std::chrono::system_clock::time_point lastModified{};
    };

    struct ArtistCredit{

        ArtistID artist{};

        enum class Role{

            Primary,
            Featured,
            Composer,
            Producer,
            Remixer,
            Conductor,
            Lyricist
        };

        Role role{Role::Primary};
        std::uint32_t position{};
    };

    struct Genre{

        GenreID id{};
        std::string name{};
    };

    struct Artist{

        ArtistID id{};
        std::string name{};
        std::optional<std::string> biography{};
        std::optional<ArtworkID> artwork{};
        std::optional<std::chrono::year_month_day> formationDate{};
    };

    struct Song{

        SongID id{};
        std::string title{};

        std::vector<ArtistCredit> artists{};
        std::optional<AlbumID> album{};
        std::vector<GenreID> genres{};
        
        std::chrono::milliseconds duration{};
        std::optional<std::chrono::year_month_day> releaseDate{};
        
        std::uint32_t trackNumber{};
        std::uint32_t discNumber{};

        std::chrono::system_clock::time_point dateAdded{};

        std::vector<AudioFile> audioFiles{};
    };
    
    struct Album{

        AlbumID id{};
        std::string title{};
        std::vector<ArtistID> artists{};
        std::optional<ArtworkID> artwork{};
        std::optional<std::chrono::year_month_day> releaseDate{};
        std::optional<std::string> label{};
        std::optional<std::string> catalogNumber{};
        std::uint32_t totalTracks{};
        std::uint32_t totalDiscs{};
        bool isCompilation{false};
    };


    struct Playlist{

        PlaylistID id{};
        std::string name{};
        std::optional<ArtworkID> artwork{};
        std::chrono::system_clock::time_point creationDate{};
        std::chrono::system_clock::time_point lastUpdateDate{};
    };

    struct PlaylistEntry{

        PlaylistID playlist{};
        SongID song{};
        std::uint32_t position{};
        std::chrono::system_clock::time_point dateAdded{};
    };

    struct Artwork{

        ArtworkID id{};
        std::filesystem::path cachePath{};
        std::string mimeType{};
        std::uint32_t width{};
        std::uint32_t height{};

        enum class Type{
            
            FrontCover,
            BackCover,
            Artist,
            Other
        };

        Type type{Type::FrontCover};
    };

    struct PlaybackStatistics{

        SongID song{};
        std::uint64_t playCount{};
        std::uint64_t skipCount{};
        std::chrono::system_clock::time_point lastPlayed{};
        std::chrono::milliseconds totalPlayTime{};
    };

    enum class PlaybackStatus{

        Stopped,
        Stopping,
        Playing,
        Pausing,
        Paused,

    };

    struct PlaybackInfo{

        PlaybackStatus status{PlaybackStatus::Stopped};

        std::chrono::milliseconds position{};
        std::chrono::milliseconds duration{};

        float volume{1.0f};
        float pitch{1.0f};
        float pan{0.0f};
        
        std::shared_ptr<const std::vector<float>> pcmFrames;
    };
}       

namespace std {

    template<>
    struct hash<Rose::SongID> {
        std::size_t operator()(const Rose::SongID& v) const noexcept {
            return std::hash<std::uint64_t>{}(v.id);
        }
    };

    template<>
    struct hash<Rose::PlaylistID> {
        std::size_t operator()(const Rose::PlaylistID& v) const noexcept {
            return std::hash<std::uint64_t>{}(v.id);
        }
    };

    template<>
    struct hash<Rose::ArtistID> {
        std::size_t operator()(const Rose::ArtistID& v) const noexcept {
            return std::hash<std::uint64_t>{}(v.id);
        }
    };

    template<>
    struct hash<Rose::AlbumID> {
        std::size_t operator()(const Rose::AlbumID& v) const noexcept {
            return std::hash<std::uint64_t>{}(v.id);
        }
    };

    template<>
    struct hash<Rose::GenreID> {
        std::size_t operator()(const Rose::GenreID& v) const noexcept {
            return std::hash<std::uint64_t>{}(v.id);
        }
    };

    template<>
    struct hash<Rose::ArtworkID> {
        std::size_t operator()(const Rose::ArtworkID& v) const noexcept {
            return std::hash<std::uint64_t>{}(v.id);
        }
    };

    template<>
    struct hash<Rose::AudioFileID> {
        std::size_t operator()(const Rose::AudioFileID& v) const noexcept {
            return std::hash<std::uint64_t>{}(v.id);
        }
    };

}
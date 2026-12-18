#pragma once
#include "roseplayer/Core/Types.hpp"
#include "roseplayer/Database/Database.hpp"
#include <filesystem>
#include <shared_mutex>
#include <vector>
#include <optional>
#include <string_view>
#include <utility>

namespace Rose{

    struct SongID;
    class Database;
    class LibraryManager{

        public:

        constexpr LibraryManager(std::filesystem::path librarySql)
            :
            database(std::move(librarySql))
            {}

        bool scanUserLibrary(const std::filesystem::path& includeFile, std::size_t* addedCount, std::string* outError);
        
        SongID addSong(const std::filesystem::path& filepath);
        void removeSong(SongID id);
        void updateSong(SongID id);
    
        std::optional<Song> getSong(SongID id) const;
        std::vector<Song> getAllSongs() const;

        std::optional<std::filesystem::path> resolveAudioPath(SongID id, std::size_t version = 0) const;

        PlaylistID addPlaylist(std::string_view, SongID firstTrack = {0});
        void removePlaylist(PlaylistID id);
        void updatePlaylist(PlaylistID);
        void addToPlaylist(SongID songID, PlaylistID playlistID, std::size_t index);
        std::vector<Playlist> getAllPlaylists() const;
        std::optional<Playlist> getPlaylistData(PlaylistID id) const;
        std::vector<PlaylistEntry> getPlaylistEntries(PlaylistID id) const;
        
        std::optional<SongID> getSongID(std::string_view name) const;
        std::optional<PlaylistID> getPlaylistID(std::string_view name) const;
        
        private:

        mutable std::shared_mutex mutex{};
        Database database;
    };
}
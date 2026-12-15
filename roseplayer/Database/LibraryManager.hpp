#pragma once
#include "roseplayer/Core/Types.hpp"
#include "roseplayer/Database/Database.hpp"
#include <filesystem>
#include <vector>
namespace Rose{

    struct SongID;
    class Database;
    class LibraryManager{

        public:

        constexpr LibraryManager(const std::filesystem::path& sqlFile)
            :
            database(sqlFile)
            {}
        SongID addSong(const std::filesystem::path& filepath);
        void removeSong(SongID id);
        void updateSong(SongID id);
    
        std::optional<Song> getSong(SongID id) const;
        std::vector<Song> getAllSongs() const;
        std::optional<std::filesystem::path> resolveAudioPath(SongID id, std::size_t version = 0) const;

        PlaylistID addPlaylist(const std::string& name, SongID firstTrack);
        void removePlaylist(PlaylistID id);
        void updatePlaylist(PlaylistID);
        void addToPlaylist(SongID songID, PlaylistID playlistID, std::size_t index);
        std::vector<Playlist> getAllPlaylists() const;
        std::optional<Playlist> getPlaylist(PlaylistID id) const;

        private:

        Database database;
    };
}
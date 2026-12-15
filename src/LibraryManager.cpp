#include "roseplayer/Database/LibraryManager.hpp"
#include <optional>

namespace Rose{

    SongID LibraryManager::addSong(const std::filesystem::path& filepath){

        return database.addSong(filepath);
    }

    void LibraryManager::removeSong(SongID id){

        database.removeSong(id);
    }

    void LibraryManager::updateSong(SongID id){

        auto song = getSong(id);

        if(!song) return;

        database.updateSong(*song);
    }

    std::optional<Song> LibraryManager::getSong(SongID id) const{

        return database.getSongData(id);
    }

    std::vector<Song> LibraryManager::getAllSongs() const{

        return database.getAllSongs();
    }

    std::optional<std::filesystem::path> LibraryManager::resolveAudioPath(SongID id, std::size_t version) const{

        auto data =  database.getSongData(id);

        if(!data || version >= data->audioFiles.size()) return std::nullopt;

        return std::filesystem::path{data->audioFiles[version].path};
    }

    PlaylistID LibraryManager::addPlaylist(std::string_view name, SongID firstTrack){
        
        auto track = getSong(firstTrack);

        auto id = database.createPlaylist(name);

        if(!track) return id;

        addToPlaylist(track->id, id, 0);

        return id;
    }

    void LibraryManager::removePlaylist(PlaylistID id){

        database.removePlaylist(id);
    }

    void LibraryManager::updatePlaylist(PlaylistID id){

        auto playlist = getPlaylist(id);

        if(!playlist) return;

        database.updatePlaylist(*playlist);
    }

    void LibraryManager::addToPlaylist(SongID songID, PlaylistID playlistID, std::size_t index){

        database.addSongToPlaylist(songID, playlistID, index);
    }

    std::vector<Playlist> LibraryManager::getAllPlaylists() const{

        return database.getAllPlaylists();
    }

    std::optional<Playlist> LibraryManager::getPlaylist(PlaylistID id) const{

        return database.getPlaylistData(id);
    }

    std::optional<SongID> LibraryManager::getSongID(std::string_view name) const{

        return database.getSongID(name);
    }

    std::optional<PlaylistID> LibraryManager::getPlaylistID(std::string_view name) const{

        return database.getPlaylistID(name);
    }

}
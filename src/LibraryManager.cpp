#include "roseplayer/Database/LibraryManager.hpp"

namespace Rose{

    SongID LibraryManager::addSong(const std::filesystem::path& filepath){

        return database.addSong(filepath);
    }

    void LibraryManager::removeSong(SongID id){

        
    }

    void LibraryManager::updateSong(SongID id){


    }

    std::optional<Song> LibraryManager::getSong(SongID id) const{


    }

    std::vector<Song> LibraryManager::getAllSongs() const{


    }

    std::optional<std::filesystem::path> LibraryManager::resolveAudioPath(SongID id, std::size_t version) const{


    }

    PlaylistID LibraryManager::addPlaylist(const std::string& name, SongID firstTrack){


    }

    void LibraryManager::removePlaylist(PlaylistID id){


    }

    void LibraryManager::updatePlaylist(PlaylistID){


    }

    void LibraryManager::addToPlaylist(SongID songID, PlaylistID playlistID, std::size_t index){


    }

    std::vector<Playlist> LibraryManager::getAllPlaylists() const{


    }

    std::optional<Playlist> LibraryManager::getPlaylist(PlaylistID id) const{


    }


}
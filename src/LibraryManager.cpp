#include "roseplayer/Database/LibraryManager.hpp"
#include <filesystem>
#include <fstream>
#include <optional>
#include <stdexcept>
#include <vector>

extern "C"{

    #include <libavformat/avformat.h>
}

namespace Rose{

    namespace{

        std::vector<std::filesystem::path> getIncludePaths(const std::filesystem::path& includeFile){

            std::vector<std::filesystem::path> includes{};

            std::ifstream file{includeFile};

            if(!file) throw std::runtime_error("Could not open 'include.txt' file is missing");

            std::string line{};

            while(std::getline(file, line)){

                if(line.empty()) continue;

                includes.emplace_back(line);
            }
            
            return includes;
        }

        bool isSoundFile(const std::filesystem::path& path){

            AVFormatContext* formatContext = nullptr;

            if(avformat_open_input(&formatContext, path.string().c_str(), nullptr, nullptr) < 0) return false;

            if(avformat_find_stream_info(formatContext, nullptr) < 0){

                avformat_close_input(&formatContext);

                return false;
            }

            bool hasAudio = false;

            for(std::size_t x = 0; x < formatContext->nb_streams; ++x){

                if(formatContext->streams[x]->codecpar->codec_type == AVMEDIA_TYPE_AUDIO){

                    hasAudio = true;

                    break;
                }
            }

            avformat_close_input(&formatContext);

            return hasAudio;
        }
    }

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

    void LibraryManager::scanUserLibrary(const std::filesystem::path& includeFile){

        auto includes = getIncludePaths(includeFile);

        for(const auto& path : includes){

            if(std::filesystem::is_directory(path)){

                for(const auto& entry : std::filesystem::directory_iterator(path)){

                    if(!entry.is_regular_file()) continue;

                    if(!isSoundFile(entry.path())) continue;

                    addSong(entry.path());
                }

            }else if(std::filesystem::is_regular_file(path)){
                
                if(!isSoundFile(path)) continue;
                
                addSong(path);
            }
        }
    }
}
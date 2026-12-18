#include "roseplayer/Database/LibraryManager.hpp"
#include "roseplayer/Core/Types.hpp"
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <system_error>
#include <vector>

extern "C"{

    #include <libavformat/avformat.h>
}

namespace Rose{

    namespace{

        bool tryGetIncludePaths(const std::filesystem::path& includeFile, std::vector<std::filesystem::path>& outIncludes, std::string* outError){

            std::error_code ec{};

            if(!std::filesystem::exists(includeFile, ec) || ec){

                if(outError) *outError = "Include file not found: " + includeFile.string() + (ec ? (" (" + ec.message() + ")") : "");

                return false;
            }

            std::ifstream file{includeFile};

            if(!file.is_open()){

                if(outError) *outError = "Could not open include file: " + includeFile.string();

                return false;
            }

            outIncludes.clear();

            std::string line{};

            while(std::getline(file, line)){

                if(!line.empty() && line.back() == '\r') line.pop_back();

                if(line.empty()) continue;

                outIncludes.emplace_back(line);
            }

            return true;
        }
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

    SongID LibraryManager::addSong(const std::filesystem::path& filepath){

        std::unique_lock lock{mutex};

        return database.addSong(filepath);
    }

    void LibraryManager::removeSong(SongID id){

        std::unique_lock lock{mutex};

        database.removeSong(id);
    }

    void LibraryManager::updateSong(SongID id){

        std::unique_lock lock{mutex};

        auto song = getSong(id);

        if(!song) return;

        database.updateSong(*song);
    }

    std::optional<Song> LibraryManager::getSong(SongID id) const{

        std::shared_lock lock{mutex};

        return database.getSongData(id);
    }

    std::vector<Song> LibraryManager::getAllSongs() const{

        std::shared_lock lock{mutex};

        return database.getAllSongs();
    }

    std::optional<std::filesystem::path> LibraryManager::resolveAudioPath(SongID id, std::size_t version) const{

        std::shared_lock lock{mutex};

        auto data =  database.getSongData(id);

        if(!data || version >= data->audioFiles.size()) return std::nullopt;

        return std::filesystem::path{data->audioFiles[version].path};
    }

    PlaylistID LibraryManager::addPlaylist(std::string_view name, SongID firstTrack){
        
        std::unique_lock lock{mutex};

        auto id = database.createPlaylist(name);
        
        if(firstTrack.id != 0 ){

            auto track = getSong(firstTrack);

            if(!track) return id;

            addToPlaylist(track->id, id, 0);
        }
        
        return id;
    }

    void LibraryManager::removePlaylist(PlaylistID id){

        std::unique_lock lock{mutex};

        database.removePlaylist(id);
    }

    void LibraryManager::updatePlaylist(PlaylistID id){

        std::unique_lock lock{mutex};

        auto playlist = getPlaylistData(id);

        if(!playlist) return;

        database.updatePlaylist(*playlist);
    }

    void LibraryManager::addToPlaylist(SongID songID, PlaylistID playlistID, std::size_t index){

        std::unique_lock lock{mutex};

        database.addSongToPlaylist(songID, playlistID, index);
    }

    std::vector<Playlist> LibraryManager::getAllPlaylists() const{

        std::shared_lock lock{mutex};

        return database.getAllPlaylists();
    }

    std::optional<Playlist> LibraryManager::getPlaylistData(PlaylistID id) const{

        std::shared_lock lock{mutex};

        return database.getPlaylistData(id);
    }

    std::optional<SongID> LibraryManager::getSongID(std::string_view name) const{

        std::shared_lock lock{mutex};

        return database.getSongID(name);
    }

    std::optional<PlaylistID> LibraryManager::getPlaylistID(std::string_view name) const{

        std::shared_lock lock{mutex};

        return database.getPlaylistID(name);
    }

    bool LibraryManager::scanUserLibrary(const std::filesystem::path& includeFile, std::size_t* addedCount, std::string* outError){

        std::vector<std::filesystem::path> includes{};

        if(!tryGetIncludePaths(includeFile, includes, outError)) return false;

        std::vector<std::filesystem::path> audioFiles{};

        for(const auto& path : includes){

            std::error_code ec{};

            if(std::filesystem::is_directory(path, ec)){

                std::filesystem::directory_iterator it{path, std::filesystem::directory_options::skip_permission_denied, ec};

                if(ec){

                    if(outError) *outError = "Failed iterating directory '" + path.string() + "': " + ec.message();

                    continue;
                }

                for(const auto& entry : it){

                    std::error_code entryEc{};

                    if(!entry.is_regular_file(entryEc) || entryEc) continue;

                    if(!isSoundFile(entry.path())) continue;

                    audioFiles.push_back(entry.path());
                }

            }else if(!ec && std::filesystem::is_regular_file(path, ec) && !ec){

                if(isSoundFile(path)) audioFiles.push_back(path);
            }
        }

        std::size_t added{0};

        {
            std::unique_lock lock{mutex};

            for(const auto& file : audioFiles){

                database.addSong(file);

                ++added;
            }
        }

        if(addedCount) *addedCount = added;

        return true;
    }

    std::vector<PlaylistEntry> LibraryManager::getPlaylistEntries(PlaylistID id) const{

        return database.getPlaylistEntries(id);
    }
}
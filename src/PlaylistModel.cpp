#include "roseplayer/UI/PlaylistModel.hpp"
#include "roseplayer/Core/Types.hpp"
#include "roseplayer/Utils/StringUtils.hpp"
#include <cstddef>
#include <numeric>
#include <optional>
#include <random>
#include <vector>

namespace Rose::UI{

    void PlaylistModel::setPlaylists(std::vector<Playlist> fetched){

        std::lock_guard lock{mutex};

        playlists = std::move(fetched);
        
        playlistsDisplayOrder.resize(playlists.size());
        
        std::iota(playlistsDisplayOrder.begin(), playlistsDisplayOrder.end(), 0);

        selectedPlaylistIndex = 0;

        rebuildPlaylistsLabelsLocked();
    }

    void PlaylistModel::filter(){

        std::lock_guard lock{mutex};

        playlistsDisplayOrder.clear();

        const auto search = Utils::toLower(searchQuery);

        for(std::size_t x = 0; x < playlists.size(); x ++){

            if(Utils::toLower(playlists[x].name).find(search) != std::string::npos) playlistsDisplayOrder.push_back(x);
        }

        selectedPlaylistIndex = 0;

        rebuildPlaylistsLabelsLocked();

    }

    void PlaylistModel::sortPlaylistsAlphabetically(){

        std::lock_guard lock{mutex};

        if(playlistsDisplayOrder.empty()) return;

        if(selectedPlaylistIndex < 0 || selectedPlaylistIndex >= static_cast<int>(playlistsDisplayOrder.size())) selectedPlaylistIndex = 0;
            
        const auto currentID = playlists[playlistsDisplayOrder[selectedPlaylistIndex]].id;

        std::sort(playlistsDisplayOrder.begin(), playlistsDisplayOrder.end(), [this](std::size_t a, std::size_t b){

            return playlists[a].name < playlists[b].name;
        });

        rebuildPlaylistsLabelsLocked();

        auto it = std::find_if(playlistsDisplayOrder.begin(), playlistsDisplayOrder.end(), [&](std::size_t index){

            return playlists[index].id == currentID;
        });

        selectedPlaylistIndex = static_cast<int>(std::distance(playlistsDisplayOrder.begin(), it));
    }

    void PlaylistModel::sortPlaylistsRandomly(){

        std::lock_guard lock{mutex};

        if(playlistsDisplayOrder.empty()) return;

        if(selectedPlaylistIndex < 0 || selectedPlaylistIndex >= static_cast<int>(playlistsDisplayOrder.size())) selectedPlaylistIndex = 0;
        
        const auto currentID = playlists[playlistsDisplayOrder[selectedPlaylistIndex]].id;

        static thread_local std::mt19937 rng{std::random_device{}()};

        std::shuffle(playlistsDisplayOrder.begin(), playlistsDisplayOrder.end(), rng);

        rebuildPlaylistsLabelsLocked();

        auto it = std::find_if(playlistsDisplayOrder.begin(), playlistsDisplayOrder.end(), [&](std::size_t index){

            return playlists[index].id == currentID;
        });

        selectedPlaylistIndex = (it != playlistsDisplayOrder.end()) ? static_cast<int>(std::distance(playlistsDisplayOrder.begin(), it)) : 0;
    }

    void PlaylistModel::shuffle(){

        std::lock_guard lock{mutex};

        if(tracksDisplayOrder.empty()) return;

        const auto currentTrackID = currentPlaylistTracks[tracksDisplayOrder[selectedSongIndex]].id;

        static thread_local std::mt19937 rng{std::random_device{}()};

        std::shuffle(tracksDisplayOrder.begin(), tracksDisplayOrder.end(),rng);

        auto it = std::find_if(tracksDisplayOrder.begin(), tracksDisplayOrder.end(), [&](std::size_t index){

            return currentPlaylistTracks[index].id == currentTrackID;
        });

        selectedSongIndex = static_cast<int>(std::distance(tracksDisplayOrder.begin(), it));

        rebuildCurrentPlaylistLabelsLocked();

    }

    std::optional<Song> PlaylistModel::currentSong() const{

        std::lock_guard lock{mutex};

        if(selectedSongIndex < 0 || selectedSongIndex >= static_cast<int>(tracksDisplayOrder.size())) return std::nullopt;

        const auto index = tracksDisplayOrder[selectedSongIndex];

        return currentPlaylistTracks[index];
    }

    std::optional<Playlist> PlaylistModel::currentPlaylist() const{

        std::lock_guard lock{mutex};

        if(selectedPlaylistIndex < 0 || selectedPlaylistIndex >= static_cast<int>(playlistsDisplayOrder.size())) return std::nullopt;

        const auto index = playlistsDisplayOrder[selectedPlaylistIndex];

        return playlists[index];
    }

    std::size_t PlaylistModel::totalPlaylistCount() const{

        std::lock_guard lock{mutex};

        return playlists.size();
    }

    std::size_t PlaylistModel::totalTracksCount() const{

        std::lock_guard lock{mutex};

        return currentPlaylistTracks.size();
    }

    void PlaylistModel::rebuildPlaylistsLabelsLocked(){


        playlistsLabels.clear();

        for(const auto index : playlistsDisplayOrder){

            playlistsLabels.push_back(playlists[index].name);
        }

        playlistsLabels.emplace_back("---Add a new playlist---");
    }

    void PlaylistModel::rebuildCurrentPlaylistLabelsLocked(){

        tracksLabels.clear();
        
        tracksLabels.reserve(tracksDisplayOrder.size());

        std::size_t trackNumber{1};

        for(std::size_t x = 0; x < tracksDisplayOrder.size(); x ++){

            const auto songIndex = tracksDisplayOrder[x];

            tracksLabels.push_back(std::format("{}: {}", std::to_string(x + 1), currentPlaylistTracks[songIndex].title));

        }
    }

    void PlaylistModel::setSongs(std::vector<Song> fetched){

        std::lock_guard lock{mutex};

        currentPlaylistTracks = std::move(fetched);

        tracksDisplayOrder.resize(currentPlaylistTracks.size());
        
        std::iota(tracksDisplayOrder.begin(), tracksDisplayOrder.end(), 0);

        rebuildCurrentPlaylistLabelsLocked();

        if(currentPlaylistTracks.empty()){

            selectedSongIndex = 0;

        }else if (selectedSongIndex >= static_cast<int>(tracksLabels.size())){

            selectedSongIndex = static_cast<int>(tracksLabels.size()) - 1;
        }
    }

}
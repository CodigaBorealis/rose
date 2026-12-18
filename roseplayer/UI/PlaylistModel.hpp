#pragma once
#include "roseplayer/Core/Types.hpp"
#include <mutex>
#include <vector>

namespace Rose::UI{

    class PlaylistModel{

        public:
        
        mutable std::mutex mutex;
        std::vector<Playlist> playlists{};
        std::vector<Song> currentPlaylistTracks{};

        std::vector<std::size_t> playlistsDisplayOrder{};
        std::vector<std::size_t> tracksDisplayOrder{};

        std::vector<std::string> playlistsLabels{};
        std::vector<std::string> tracksLabels{};

        std::string searchQuery{};
        int selectedPlaylistIndex = 0;
        int selectedSongIndex = 0;
        bool searching = false;

        void setPlaylists(std::vector<Playlist> fetched);
        void filter();
        void sortPlaylistsAlphabetically();
        void sortPlaylistsRandomly();
        void shuffle();
        void setSongs(std::vector<Song> fetched);

        std::optional<Playlist> currentPlaylist() const;
        std::optional<Song> currentSong() const; 
        std::size_t totalPlaylistCount() const;
        std::size_t totalTracksCount() const;
        private:

        void rebuildPlaylistsLabelsLocked();
        void rebuildCurrentPlaylistLabelsLocked();
    };
}
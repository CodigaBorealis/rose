#pragma once
#include <optional>
#include <string_view>
#include <vector>
#include <mutex>
#include <string>
#include "roseplayer/Core/Types.hpp"

namespace Rose::UI{

    class SongListModel{

        public:
        
        mutable std::mutex mutex;
        std::vector<Song> songs{};
        std::vector<std::size_t> displayOrder{};
        std::vector<std::string> labels{};
        std::string searchQuery{};
        int selectedIndex = 0;
        bool searching = false;

        void setSongs(std::vector<Song> fetched);
        void filter();
        void sortSongsAlphabetically();
        void sortSongsRandomly();
        std::optional<Song> currentSong() const;
        std::size_t totalCount() const;

        private:

        void rebuildLabelsLocked();
    };
}
#include "roseplayer/UI/SongListModel.hpp"
#include "roseplayer/Utils/StringUtils.hpp"
#include <cstddef>
#include <numeric>
#include <random>
#include <string>

namespace Rose::UI{

    void SongListModel::setSongs(std::vector<Song> fetched){

        std::lock_guard lock{mutex};
        
        songs = std::move(fetched);

        displayOrder.resize(songs.size());

        std::iota(displayOrder.begin(), displayOrder.end(), 0);

        selectedIndex = 0;

        rebuildLabelsLocked();
    }

    void SongListModel::filter(){

        std::lock_guard lock{mutex};

        displayOrder.clear();

        const auto search = Utils::toLower(searchQuery);

        for(std::size_t x = 0; x < songs.size(); x ++){

            if(Utils::toLower(songs[x].title).find(search) != std::string::npos) displayOrder.push_back(x);
        }

        selectedIndex = 0;

        rebuildLabelsLocked();
    }

    void SongListModel::sortSongsAlphabetically(){

        std::lock_guard lock{mutex};

        if(songs.empty() || displayOrder.empty()) return;

        const auto currentID = songs[displayOrder[selectedIndex]].id;

        std::sort(displayOrder.begin(), displayOrder.end(), [this](std::size_t a, std::size_t b){

            return songs[a].title < songs[b].title;
        });

        rebuildLabelsLocked();

        auto it = std::find_if(displayOrder.begin(), displayOrder.end(), [&](std::size_t index){

            return songs[index].id == currentID;
        });

        selectedIndex = (it != displayOrder.end()) ? static_cast<int>(std::distance(displayOrder.begin(), it)) : 0;
    }

    std::optional<Song> SongListModel::currentSong() const{

        std::lock_guard lock{mutex};

        if(selectedIndex < 0 || selectedIndex >= static_cast<int>(displayOrder.size())) return std::nullopt;

        return songs[displayOrder[selectedIndex]];
    }

    std::size_t SongListModel::totalCount() const{

        std::lock_guard lock{mutex};

        return songs.size();
    }

    void SongListModel::rebuildLabelsLocked(){

        labels.clear();
        
        labels.reserve(displayOrder.size());

        for(std::size_t x = 0; x < displayOrder.size(); x ++){

            labels.push_back(songs[x].title);
        }
    }

    void SongListModel::sortSongsRandomly(){

        std::lock_guard lock{mutex};

        if(songs.empty() || displayOrder.empty()) return;

        const auto currentID = songs[displayOrder[selectedIndex]].id;

        static thread_local std::mt19937 rng{std::random_device{}()};

        std::shuffle(displayOrder.begin(), displayOrder.end(), rng);

        rebuildLabelsLocked();

        auto it = std::find_if(displayOrder.begin(), displayOrder.end(), [&](std::size_t index){

            return songs[index].id == currentID;
        });

        selectedIndex = (it != displayOrder.end()) ? static_cast<int>(std::distance(displayOrder.begin(), it)) : 0;

    }
}
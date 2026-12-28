#pragma once
#include "roseplayer/UI/SongListModel.hpp"
#include "roseplayer/UI/VisualizerState.hpp"
#include <ftxui/component/app.hpp>
#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <vector>

namespace Rose{

    class Player;
    class LibraryManager;
}

namespace Rose::UI{

    class SongSubsystem{

        public:
        
        SongSubsystem(LibraryManager& library, Player& player, ftxui::ScreenInteractive& screen)
            :
            library(library),
            player(player),
            screen(screen)
            {}

        void initialize();
        void reload();
        void sortAlphabetically();
        void sortRandomly();
        const ftxui::Component& render() const;
        SongListModel& model() noexcept;

        private:

        void buildScreen();

        LibraryManager& library;
        Player& player;
        ftxui::ScreenInteractive& screen;
        SongListModel songList{};
        VisualizerState visualizer{};
        std::string lastPlayedTrack{"Nothing is playing"};
        std::string playbackState{"Stopped"};
        int activeComponent{1};
        ftxui::Component screenComponent;
    };

}
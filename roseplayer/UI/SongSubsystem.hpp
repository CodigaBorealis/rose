#pragma once
#include "roseplayer/UI/SongListModel.hpp"
#include "roseplayer/UI/VisualizerState.hpp"
#include <ftxui/component/app.hpp>
#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>

namespace Rose{

    class Player;
    class LibraryManager;
}

namespace Rose::UI{

    namespace Theme{
        
        struct Theme;
    }

    class SongSubsystem{

        public:
        
        SongSubsystem(UI::Theme::Theme& theme, LibraryManager& library, Player& player, ftxui::ScreenInteractive& screen)
            :
            theme(theme),
            library(library),
            player(player),
            screen(screen)
            {}

        void initialize();
        void reload();
        const ftxui::Component& render() const;
        SongListModel& model() noexcept;

        private:

        void buildScreen();

        const UI::Theme::Theme& theme;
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
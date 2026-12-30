#pragma once

#include "roseplayer/UI/PlaylistModel.hpp"
#include "roseplayer/UI/SongListModel.hpp"
#include <ftxui/component/app.hpp>
#include <ftxui/component/screen_interactive.hpp>
namespace Rose{

    class LibraryManager;
    class Player;
}

namespace Rose::UI{
    
    namespace Theme{
        
        struct Theme;
    }

    class PlaylistSubsystem{

        public:
        
        PlaylistSubsystem(UI::Theme::Theme& theme, Player& player, LibraryManager& library, ftxui::ScreenInteractive& screen)
            :
            theme(theme),
            player(player),
            library(library),
            screen(screen)
            {}

        void initialize();
        void reload();

        const ftxui::Component& render() const;

        private:

        void buildScreen();
        void buildModal();
        
        const UI::Theme::Theme& theme;
        Player& player;
        LibraryManager& library;
        SongListModel songList{};

        PlaylistModel playlistList;

        ftxui::ScreenInteractive& screen;

        ftxui::Component screenComponent;
        ftxui::Component playlistMenu;
        ftxui::Component trackMenu;
        ftxui::Component leftPanel;
        ftxui::Component rightPanel;
        ftxui::Component content;
        ftxui::Component modal;

        bool showCreatePlaylistModal{false};

        std::string currentPlaylist{"Tracks"};

    };

}
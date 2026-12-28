#pragma once

#include "roseplayer/UI/PlaylistModel.hpp"
#include "roseplayer/UI/SongListModel.hpp"
#include <ftxui/component/app.hpp>
#include <ftxui/component/screen_interactive.hpp>
namespace Rose{

    class LibraryManager;

}
namespace Rose::UI{
    
    class PlaylistSubsystem{

        public:
        
        PlaylistSubsystem(LibraryManager& library, ftxui::ScreenInteractive& screen)
            :
            library(library),
            screen(screen)
            {}

        void initialize();
        void reload();

        const ftxui::Component& render() const;

        private:

        void buildScreen();
        void buildModal();
        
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

    };

}
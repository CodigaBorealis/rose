#include "roseplayer/UI/PlaylistSubsystem.hpp"
#include "roseplayer/Database/LibraryManager.hpp"
#include "roseplayer/Player/Player.hpp"
#include "roseplayer/UI/PlayerControls.hpp"
#include "roseplayer/UI/SongListModel.hpp"
#include "roseplayer/UI/Theme.hpp"
#include <ftxui/component/component.hpp>
#include <ftxui/component/component_options.hpp>
#include <ftxui/dom/elements.hpp>

namespace Rose::UI{

    void PlaylistSubsystem::buildScreen(){

        ftxui::MenuOption playlistOptions;
        
        ftxui::MenuOption trackOptions;

        playlistOptions.on_enter = [this]{

            const auto selected = playlistList.selectedPlaylistIndex;

            if(selected == static_cast<int>(playlistList.playlists.size())){
                
                showCreatePlaylistModal = true;

                return;
            }

            if(selected < 0 || selected >= static_cast<int>(playlistList.playlists.size())) return;
            
            const auto playlistID = playlistList.playlists[selected].id;
            
            currentPlaylist = playlistList.playlists[selected].name;

            auto entries = library.getPlaylistEntries(playlistID);

            std::unordered_map<SongID, std::size_t> songIndexById;

            songIndexById.reserve(songList.songs.size());

            for(std::size_t x = 0; x < songList.songs.size(); ++x){

                songIndexById.emplace(songList.songs[x].id, x);
            }

            std::vector<Song> tracks;

            tracks.reserve(entries.size());

            for(const auto& entry : entries){

                auto it = songIndexById.find(entry.song);

                if(it != songIndexById.end()) tracks.push_back(songList.songs[it->second]);
                
            }

            playlistList.setSongs(std::move(tracks));

            screen.Post(ftxui::Event::Custom);
            
        };

        trackOptions.on_enter = [this]{

            auto song = playlistList.currentSong();

            if(!song) return;

            player.playTrack(song->id);
        };  

        playlistMenu = ftxui::Menu(&playlistList.playlistsLabels, &playlistList.selectedPlaylistIndex, playlistOptions);

        trackMenu = ftxui::Menu(&playlistList.tracksLabels, &playlistList.selectedSongIndex, trackOptions);

        leftPanel = ftxui::Renderer(playlistMenu, [this] {

            return ftxui::vbox({
                ftxui::text("Playlists") | ftxui::bold | ftxui::color(theme.primary),
                ftxui::separator(),
                playlistMenu->Render()
                    | ftxui::vscroll_indicator
                    | ftxui::frame
                    | ftxui::flex
                    | ftxui::color(theme.foreground)

            }) | ftxui::border | ftxui::flex | ftxui::color(theme.border);
        });

        rightPanel = ftxui::Renderer(trackMenu, [this] {

            return ftxui::vbox({
                ftxui::text(currentPlaylist) | ftxui::bold | ftxui::color(theme.primary),
                ftxui::separator(),
                trackMenu->Render()
                    | ftxui::vscroll_indicator
                    | ftxui::frame
                    | ftxui::flex
                    | ftxui::color(theme.foreground)
            }) | ftxui::border | ftxui::flex | ftxui::color(theme.border);
        });

        auto panels = ftxui::Container::Horizontal({

            leftPanel | ftxui::flex,
            rightPanel | ftxui::flex
        });

        auto controlsPanel = ftxui::Renderer([this] {

            return ftxui::hbox({
                ftxui::text(std::format("[{}] New playlist [{}] Reload",
                     Controls::PlaylistScreen::CREATE,
                    Controls::PlaylistScreen::RELOAD))
                    | ftxui::vscroll_indicator
                    | ftxui::frame
                    | ftxui::flex
                    | ftxui::color(theme.accent)
            })
            | ftxui::border
            | ftxui::color(theme.border)
            | ftxui::size(ftxui::HEIGHT, ftxui::EQUAL, 3);
            
        });

        content = ftxui::Container::Vertical({

            panels | ftxui::flex,
            controlsPanel
        });

        buildModal();
        
        screenComponent = ftxui::Modal(content, modal, &showCreatePlaylistModal);

        screenComponent = ftxui::CatchEvent(screenComponent, [this](ftxui::Event event){

            if(showCreatePlaylistModal){

                if(event == ftxui::Event::Escape){

                    showCreatePlaylistModal = false;
                    return true;
                }
                
                return false;
            }

            if(event == ftxui::Event::Tab) return true;
            
            if(event == ftxui::Event::Character(Controls::PlaylistScreen::CREATE)){

                showCreatePlaylistModal = true;

                return true;
            }

            if(event == ftxui::Event::Character(Controls::PlaylistScreen::RELOAD)){

                reload();
                return true;
            }

            return false;
        });
    }

    void PlaylistSubsystem::buildModal(){

        auto songs = std::make_shared<std::vector<Song>>(library.getAllSongs());

        auto playlistName = std::make_shared<std::string>();

        struct SongSelection{

            bool selected = false;
        };

        auto selectedSongs = std::make_shared<std::vector<SongSelection>>(songs->size());

        auto songContainer = ftxui::Container::Vertical({});

        for(std::size_t x = 0; x < songs->size(); ++x){

            auto checkbox = ftxui::Checkbox((*songs)[x].title, &(*selectedSongs)[x].selected) | ftxui::color(theme.accent);

            songContainer->Add(checkbox);
        }

        auto nameInput = ftxui::Input(playlistName.get(), "Playlist name");

        auto createButton = ftxui::Button("Create", [this,songs, selectedSongs, playlistName]{

            if(playlistName->empty()) return;
            
            const auto playlistID = library.addPlaylist(*playlistName);
            
            std::size_t index = 0;

            for(std::size_t x = 0; x < songs->size(); x++){

                if(!(*selectedSongs)[x].selected) continue;

                library.addToPlaylist((*songs)[x].id, playlistID, index++);
            }

            playlistList.setPlaylists(library.getAllPlaylists());

            showCreatePlaylistModal = false;
        }) | ftxui::color(theme.primary);

        auto cancelButton = ftxui::Button("Cancel", [this]{

            showCreatePlaylistModal = false;
        }) | ftxui::color(theme.secondary);

        auto buttons = ftxui::Container::Horizontal({
            
            createButton,
            cancelButton
        });

        auto container = ftxui::Container::Vertical({

            nameInput,
            songContainer,
            buttons
        });

        modal = ftxui::Renderer(container,[=, this]{

            return ftxui::vbox({
                ftxui::text("Create playlist") | ftxui::bold | ftxui::color(theme.primary),
                ftxui::separator(),

                ftxui::text("Name:") | ftxui::color(theme.secondary),
                nameInput->Render(),

                ftxui::separator(),
                ftxui::text("Select songs:") | ftxui::bold | ftxui::color(theme.accent),

                songContainer->Render()
                    | ftxui::vscroll_indicator
                    | ftxui::frame
                    | ftxui::flex
                    | ftxui::color(theme.border)
                    ,

                ftxui::separator(),

                buttons->Render()
            })
            | ftxui::border
            | ftxui::size(ftxui::WIDTH, ftxui::LESS_THAN, 65)
            | ftxui::size(ftxui::HEIGHT, ftxui::LESS_THAN, 30);
        });

    }

    void PlaylistSubsystem::initialize(){

       reload();
       buildScreen();       
    }

    void PlaylistSubsystem::reload(){

        auto playlists = library.getAllPlaylists();

        playlistList.setPlaylists(std::move(playlists));

        auto songs = library.getAllSongs();

        songList.setSongs(std::move(songs));

        screen.PostEvent(ftxui::Event::Custom);
    }

    const ftxui::Component& PlaylistSubsystem::render() const{

        return screenComponent;
    }

}
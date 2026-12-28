#include "roseplayer/UI/PlayerUI.hpp"
#include "roseplayer/Core/Types.hpp"
#include "roseplayer/Player/Player.hpp"
#include "roseplayer/Database/LibraryManager.hpp"
#include "roseplayer/UI/KeybindRouter.hpp"
#include "roseplayer/UI/PlayerControls.hpp"
#include "roseplayer/UI/PlaylistModel.hpp"
#include "roseplayer/UI/SongListModel.hpp"
#include "roseplayer/UI/VisualizerState.hpp"
#include "roseplayer/Utils/StringUtils.hpp"
#include <cstddef>
#include <ftxui/component/app.hpp>
#include <ftxui/component/component.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/elements.hpp>
#include <atomic>
#include <chrono>
#include <format>
#include <ftxui/dom/node.hpp>
#include <ftxui/screen/color.hpp>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <thread>
#include <vector>
#include <functional>
#include <array>
#include <algorithm>
#include <cmath>

namespace Rose{

    struct PlayerUI::Impl{

        Impl(Player& player, LibraryManager& library, std::move_only_function<void()> onClose)
            :
            player(player),
            library(library),
            onClose(std::move(onClose)),
            screen(ftxui::ScreenInteractive::Fullscreen())
            {}

        ~Impl() = default;

        using Command = std::function<void()>;
        
        Player& player;
        LibraryManager& library;
        std::move_only_function<void()> onClose;
        std::atomic<bool> closeNotified{false};

        ftxui::ScreenInteractive screen;
        std::atomic<bool> running{false};
        std::jthread uiThread;
        std::jthread refreshThread;

        UI::SongListModel songList{};
        UI::PlaylistModel playlistList{};
        UI::KeybindRouter keybinds{};
        UI::VisualizerState visualizer{};

        std::string lastPlayedTrack{"Nothing is playing"};
        std::string playbackState{"Stopped"};

        int selectedTab{0};
        int activeComponent{1};
        bool showCreatePlaylistModal{false};

        ftxui::Component modal;
        ftxui::Component tabs;
        ftxui::Component songsScreen;
        ftxui::Component playlistsScreen;
        ftxui::Component settingsScreen;

        void initializeCommands();
        void runUILoop();
        void requestStop();
        void reloadSongs();
        void reloadPlaylists();
        void notifyAppClose();

        ftxui::Component renderSongsScreen();
        ftxui::Component renderPlaylistsScreen();
        ftxui::Component renderSettingsScreen();

        ftxui::Component renderCreatePlaylistModal();

        ftxui::Element buildTabBar() const;

    };


    void PlayerUI::Impl::reloadPlaylists(){

        auto fetched = library.getAllPlaylists();

        playlistList.setPlaylists(std::move(fetched));

        if(running.load()) screen.Post(ftxui::Event::Custom);
    }

    ftxui::Element PlayerUI::Impl::buildTabBar() const{

        static constexpr std::array<std::string_view, 3> tabs{"Songs", "Playlists", "Settings"};

        ftxui::Elements tabItems;

        tabItems.reserve(tabs.size() * 2);

        for(std::size_t x = 0; x < tabs.size(); ++x){
            
            auto label = ftxui::text(std::string(tabs[x]));

            if(x == selectedTab){

                label = label | ftxui::bold | ftxui::inverted;

            }else{

                label = label | ftxui::dim;
            }

            tabItems.push_back(std::move(label));

            if(x + 1 < tabs.size())  tabItems.push_back(ftxui::text("  |  "));
        
        }

        return ftxui::hbox(std::move(tabItems)) | ftxui::border;
    };

    void PlayerUI::Impl::runUILoop(){

        auto outerContainer = ftxui::Container::Vertical({tabs});

        auto root = ftxui::Renderer(outerContainer, [this]{

            return ftxui::vbox({
                
                buildTabBar(),
                tabs->Render() | ftxui::flex,
                
            })| ftxui::flex;
        
        });

        auto component = ftxui::CatchEvent(root, [this](ftxui::Event event){

            if(showCreatePlaylistModal) return false;
            
            if(event == ftxui::Event::Tab) {

                selectedTab = (selectedTab + 1) % 3;

                if(selectedTab == 0) reloadSongs();

                if(selectedTab == 1) reloadPlaylists();

                return true;
            }

            return keybinds.dispatch(event, songList.searching);
        });
                
        refreshThread = std::jthread([this](std::stop_token token){

            while(!token.stop_requested() && running.load()){

                std::this_thread::sleep_for(std::chrono::milliseconds{16});

                if(token.stop_requested() || !running.load()) break;

                screen.PostEvent(ftxui::Event::Custom);
            }
        }); 

        screen.Loop(component);

        refreshThread.request_stop();

        if(refreshThread.joinable()) refreshThread.join();

        running.store(false);

        player.requestShutdown();
        notifyAppClose();
    }   

    void PlayerUI::Impl::requestStop(){

        if(!running.exchange(false)) return;

        player.requestShutdown();
        screen.Exit();
    }

    PlayerUI::PlayerUI(Player& player, LibraryManager& library, CloseCallback onClose)
        :
        impl(std::make_unique<Impl>(player, library, std::move(onClose)))
        {}

    PlayerUI::~PlayerUI(){

        impl->closeNotified.store(true);
        stop();
    }

    void PlayerUI::start(){

        if(impl->running.exchange(true)) return;

        impl->reloadSongs();
        impl->reloadPlaylists();

        impl->initializeCommands();
        
        impl->songsScreen = impl->renderSongsScreen();
        impl->playlistsScreen = impl->renderPlaylistsScreen();
        impl->settingsScreen = impl->renderSettingsScreen();

        impl->tabs = ftxui::Container::Tab({impl->songsScreen, impl->playlistsScreen, impl->settingsScreen}, &impl->selectedTab);

        impl->uiThread = std::jthread([this](std::stop_token){

                impl->runUILoop();
        });
        
    }

    void PlayerUI::requestStop(){

        impl->requestStop();
    }

    void PlayerUI::stop(){

        requestStop();

        if(impl->refreshThread.joinable()){

            impl->refreshThread.request_stop();
            impl->refreshThread.join();
        }

        if(impl->uiThread.joinable()) impl->uiThread.join();
    }

    bool PlayerUI::isRunning() const noexcept{

        return impl->running.load();
    }

    ftxui::Component PlayerUI::Impl::renderSongsScreen(){

        auto menuOption = ftxui::MenuOption::Vertical();
    
        menuOption.on_enter = [this] {

            if(const auto selected = songList.currentSong()){

                lastPlayedTrack = selected->title;
                playbackState = "Now Playing";
                player.playTrack(selected->id);
            }
        };

        auto inputOption = ftxui::InputOption::Default();

        inputOption.on_change = [this]{

            songList.filter();
            if(running.load())  screen.PostEvent(ftxui::Event::Custom);
        
        };

        auto searchInput = ftxui::Input(&songList.searchQuery, "Search songs...", inputOption);

        auto menu = ftxui::Menu(&songList.labels, &songList.selectedIndex, menuOption);

        auto container = ftxui::Container::Tab({

            searchInput,
            menu

        }, &activeComponent);

        constexpr auto seekStep = std::chrono::milliseconds{5000};

        auto screenComponent = ftxui::Renderer(container, [this, menu, searchInput]{

        auto info = player.info();

            const float volume = info.volume;
            const float pitch = info.pitch;
            const float pan = info.pan;

            const float pitchRatio = std::clamp((pitch - 0.1f) / 1.9f, 0.0f, 1.0f);
            const float panRatio = (pan + 1.0f) / 2.0f;

            const double posSec = info.position.count() / 1000.0;
            const double durSec = info.duration.count() / 1000.0;
            const float ratio = durSec > 0.0 ? static_cast<float>(std::clamp(posSec / durSec, 0.0, 1.0)) : 0.0f;

            const std::size_t totalSongs = songList.totalCount();

            auto libraryPanel = ftxui::vbox({
                ftxui::text(std::format("Library ({} tracks)", totalSongs)) | ftxui::bold,
                ftxui::separator(),
                searchInput->Render(),
                ftxui::separator(),
                totalSongs == 0 ? (ftxui::text("No songs found.") | ftxui::dim) : (menu->Render() | ftxui::vscroll_indicator | ftxui::frame | ftxui::flex),
            }) | ftxui::border | ftxui::flex;

            const bool isPlaying = (info.status == PlaybackStatus::Playing);

            if(info.pcmFrames && !info.pcmFrames->empty() && isPlaying) visualizer.updateFromPCM(*info.pcmFrames);
        

            auto playbackPanel = ftxui::vbox({

                ftxui::text(lastPlayedTrack) | ftxui::bold,
                ftxui::text(std::format("{} / {}", Utils::formatTime(posSec), Utils::formatTime(durSec))),
                ftxui::gauge(ratio),
                ftxui::text(playbackState) | ftxui::dim,
                ftxui::separator(),
                visualizer.render(isPlaying) | ftxui::flex,
                ftxui::separator(),
                ftxui::text(std::format("Volume: {:.0f}%", volume * 100)),
                ftxui::gauge(volume),
                ftxui::text(std::format("Pitch: {:.2f}x", pitch)),
                ftxui::gauge(pitchRatio),
                ftxui::text(std::format("Pan: {}{:.0f}%", pan < 0 ? "L " : pan > 0 ? "R " : "C ", std::abs(pan) * 100)),
                ftxui::gauge(panRatio),
            }) | ftxui::border | ftxui::flex;

            auto middleSplit = ftxui::hbox({

            libraryPanel | ftxui::size(ftxui::WIDTH, ftxui::EQUAL, 50),
            playbackPanel | ftxui::flex,
            }) | ftxui::flex;

            auto controlsPanel = ftxui::hbox({

                ftxui::text("[p] Pause  [r] Resume  [s] Stop  [-/=] Pitch  [[/]] Pan  [,/.] Volume  [m] Mute  [k] sort  [f] find")
                | ftxui::vscroll_indicator | ftxui::frame | ftxui::flex,
            }) | ftxui::border | ftxui::size(ftxui::HEIGHT, ftxui::EQUAL, 3);

            return ftxui::vbox({
                std::move(middleSplit),
                std::move(controlsPanel),
            }) | ftxui::flex;
        });

        return ftxui::CatchEvent(screenComponent, [this, seekStep, searchInput, menu](ftxui::Event event){

            if(event == ftxui::Event::Tab) return true;

            if(event == ftxui::Event::Escape && songList.searching){
                
                songList.searching = false;

                activeComponent = 1;

                menu->TakeFocus();

                return true;
            }

            if(event == ftxui::Event::Character('f') && !songList.searching){

                songList.searching = true;

                activeComponent = 0;

                searchInput->TakeFocus();

                return true;
            }

            if(songList.searching) return false;

            // Shift + Left / Right
            if(event == ftxui::Event::Special("\x1B[1;2D")){

                const auto info = player.info();

                const auto target = std::max(info.position - seekStep / 5, info.position.zero());

                player.seek(target);

                return true;
            }

            if(event == ftxui::Event::Special("\x1B[1;2C")){

                const auto info = player.info();

                const auto target = std::min(info.position + seekStep / 5, info.duration);

                player.seek(target);

                return true;
            }

            if(event == ftxui::Event::ArrowLeft){

                const auto info = player.info();

                const auto target = std::max(info.position - seekStep, info.position.zero());

                player.seek(target);

                return true;
            }

            if(event == ftxui::Event::ArrowRight){

                const auto info = player.info();

                const auto target = std::min(info.position + seekStep, info.duration);

                player.seek(target);
                
                return true;
            }

            //shift + space
            if(event == ftxui::Event::Special("\x1B[1;2D")){

                const auto info = player.info();

                const auto target = std::max(info.position - seekStep / 5, info.position.zero());

                player.seek(target);

                return true;
            }

            return false;
        });
    }

    ftxui::Component PlayerUI::Impl::renderPlaylistsScreen(){

        ftxui::MenuOption playlistOptions;

            playlistOptions.on_enter = [this]{

                const auto selected = playlistList.selectedPlaylistIndex;

                if(selected == static_cast<int>(playlistList.playlists.size())) showCreatePlaylistModal = true;

                
                
            };

            playlistOptions.on_change = [this]{

            const int selected = playlistList.selectedPlaylistIndex;

                if(selected < 0 || selected >= static_cast<int>(playlistList.playlists.size())){

                    playlistList.setSongs({});

                    if(running.load()) screen.Post(ftxui::Event::Custom);

                    return;
                }

                const auto playlistID = playlistList.playlists[selected].id;

                auto entries = library.getPlaylistEntries(playlistID);

                std::unordered_map<SongID, std::size_t> songIndexById;

                songIndexById.reserve(songList.songs.size());

                for(std::size_t x = 0; x < songList.songs.size(); ++x){

                    songIndexById.emplace(songList.songs[x].id, x);
                }

                std::vector<Song> tracks;

                tracks.reserve(entries.size());

                for(const auto& entry : entries){

                    if(auto it = songIndexById.find(entry.song); it != songIndexById.end()) tracks.push_back(songList.songs[it->second]);

                }
                
                playlistList.setSongs(std::move(tracks));

                if (running.load()) screen.Post(ftxui::Event::Custom);

            };

            auto playlistMenu = ftxui::Menu(&playlistList.playlistsLabels, &playlistList.selectedPlaylistIndex, playlistOptions);

            auto trackMenu = ftxui::Menu(&playlistList.tracksLabels, &playlistList.selectedSongIndex);

            auto leftPanel = ftxui::Renderer(playlistMenu, [playlistMenu]{

                return ftxui::vbox({
                    ftxui::text("Playlists") | ftxui::bold,
                    ftxui::separator(),
                    playlistMenu->Render()
                        | ftxui::vscroll_indicator
                        | ftxui::frame
                        | ftxui::flex
                }) | ftxui::border | ftxui::flex;
            });

            auto rightPanel = ftxui::Renderer(trackMenu, [trackMenu]{

                return ftxui::vbox({
                    ftxui::text("Tracks") | ftxui::bold,
                    ftxui::separator(),
                    trackMenu->Render()
                        | ftxui::vscroll_indicator
                        | ftxui::frame
                        | ftxui::flex
                }) | ftxui::border | ftxui::flex;
            });

            auto content = ftxui::Container::Horizontal({
                leftPanel,
                rightPanel
            });

            modal = renderCreatePlaylistModal();

            return ftxui::Modal(
                content,
                modal,
                &showCreatePlaylistModal
            );
    }

    ftxui::Component PlayerUI::Impl::renderSettingsScreen(){

        return ftxui::Renderer([] {

            return ftxui::vbox({
                ftxui::text("Coming soon...") | ftxui::bold,
            }) | ftxui::border | ftxui::flex;
        });

    }

    void PlayerUI::Impl::notifyAppClose(){

        if(!closeNotified.exchange(true) && onClose) onClose();

    }

    void PlayerUI::Impl::initializeCommands(){

        keybinds.bind(UI::Controls::Playback::PAUSE, [this]{

            player.pause();

            playbackState = "Paused";

        });

        keybinds.bind(UI::Controls::Playback::RESUME, [this]{

            player.resume();

            playbackState = "Now Playing";

        });

        keybinds.bind(UI::Controls::Playback::STOP, [this]{

            player.stop();

            playbackState = "Stopped";

        });

        keybinds.bind(UI::Controls::Audio::VOLUME_DOWN, [this]{ player.decreaseVolume(0.1f);});

        keybinds.bind(UI::Controls::Audio::VOLUME_UP, [this]{ player.increaseVolume(0.1f);});

        keybinds.bind(UI::Controls::Audio::PITCH_DOWN, [this]{player.decreasePitch(0.1f);});

        keybinds.bind(UI::Controls::Audio::PITCH_UP, [this]{player.increasePitch(0.1f);});

        keybinds.bind(UI::Controls::Audio::PAN_LEFT, [this]{player.panLeft(0.1f);});

        keybinds.bind(UI::Controls::Audio::PAN_RIGHT, [this]{player.panRight(0.1f);});

        keybinds.bind(UI::Controls::Audio::MUTE, [this]{player.decreaseVolume(1000.0f);});

        keybinds.bind(UI::Controls::Application::QUIT, [this]{requestStop();});

        keybinds.bind(UI::Controls::Application::SORT,[this]{

            songList.sortSongsAlphabetically();

            if(running.load()) screen.PostEvent(ftxui::Event::Custom);
        });

        keybinds.bind(UI::Controls::Application::RANDOM,[this]{

            songList.sortSongsRandomly();

            if(running.load()) screen.PostEvent(ftxui::Event::Custom);
        });

        keybinds.bind(UI::Controls::Playlist::CREATE, [this] {

            showCreatePlaylistModal = true;

            if(running.load())
                screen.PostEvent(ftxui::Event::Custom);
        });
    }

    void PlayerUI::Impl::reloadSongs(){

        auto fetched = library.getAllSongs();

        songList.setSongs(std::move(fetched));

        if(running.load()) screen.Post(ftxui::Event::Custom);
    }

    ftxui::Component PlayerUI::Impl::renderCreatePlaylistModal(){

        auto songs = std::make_shared<std::vector<Song>>(library.getAllSongs());

        auto playlistName = std::make_shared<std::string>();

        struct SongSelection{

            bool selected = false;
        };

        auto selectedSongs = std::make_shared<std::vector<SongSelection>>(songs->size());

        auto songContainer = ftxui::Container::Vertical({});

        for(std::size_t x = 0; x < songs->size(); ++x){

            auto checkbox = ftxui::Checkbox((*songs)[x].title, &(*selectedSongs)[x].selected);

            songContainer->Add(checkbox);
        }

        auto nameInput = ftxui::Input(playlistName.get(), "Playlist name");

        auto createButton = ftxui::Button("Create", [this,songs, selectedSongs, playlistName]{

            if(playlistName->empty()) return;
            
            auto playlistID = library.addPlaylist(*playlistName);

            std::size_t index = 0;

            for(std::size_t x = 0; x < songs->size(); x++){

                if(!(*selectedSongs)[x].selected) continue;

                library.addToPlaylist((*songs)[x].id, playlistID, index++);
            }

            playlistList.setPlaylists(library.getAllPlaylists());

            showCreatePlaylistModal = false;
        });

        auto cancelButton = ftxui::Button("Cancel", [this]{

            showCreatePlaylistModal = false;
        });

        auto buttons = ftxui::Container::Horizontal({
            
            createButton,
            cancelButton
        });

        auto container = ftxui::Container::Vertical({

            nameInput,
            songContainer,
            buttons
        });

        return ftxui::Renderer(container,[=]{

            return ftxui::vbox({
                ftxui::text("Create playlist") | ftxui::bold,
                ftxui::separator(),

                ftxui::text("Name:"),
                nameInput->Render(),

                ftxui::separator(),
                ftxui::text("Select songs:") | ftxui::bold,

                songContainer->Render()
                    | ftxui::vscroll_indicator
                    | ftxui::frame
                    | ftxui::flex,

                ftxui::separator(),

                buttons->Render()
            })
            | ftxui::border
            | ftxui::size(ftxui::WIDTH, ftxui::LESS_THAN, 65)
            | ftxui::size(ftxui::HEIGHT, ftxui::LESS_THAN, 30);
        });
    }
}
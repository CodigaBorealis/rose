#include "roseplayer/UI/PlayerUI.hpp"
#include "roseplayer/Core/Types.hpp"
#include "roseplayer/Player/Player.hpp"
#include "roseplayer/Database/LibraryManager.hpp"
#include "roseplayer/UI/PlayerControls.hpp"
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
#include <iterator>
#include <memory>
#include <thread>
#include <unordered_map>
#include <vector>
#include <functional>
#include <array>
#include <numeric>
#include <algorithm>
#include <cctype>

namespace Rose{

    namespace{
        
        std::string formatTime(double totalSeconds){

            const auto total = static_cast<std::int64_t>(totalSeconds);

            const auto hours   = total / 3600;
            const auto minutes = (total % 3600) / 60;
            const auto seconds = total % 60;

            if(hours > 0) return std::format("{:02}:{:02}:{:02}", hours, minutes, seconds);

            return std::format("{:02}:{:02}", minutes, seconds);
        }
    
    }
    struct PlayerUI::Impl{

        Impl(Player& player, LibraryManager& library, std::move_only_function<void()> onClose)
            :
            player(player),
            library(library),
            onClose(std::move(onClose)),
            screen(ftxui::ScreenInteractive::Fullscreen())
            {}

        ~Impl() = default;

        enum class View{

            Songs,
            Playlists,
            Albums,
            Settings
        };

        using Command = std::function<void()>;
        
        Player& player;
        LibraryManager& library;
        std::move_only_function<void()> onClose;
        std::atomic<bool> closeNotified{false};

        ftxui::ScreenInteractive screen;
        std::atomic<bool> running{false};
        std::jthread uiThread;
        std::jthread refreshThread;

        std::vector<Song> songs{};
        std::vector<std::size_t> displayOrder{};
        std::vector<std::string> songLabels{};
        int selectedSong = 0;
        mutable std::mutex libraryMutex;
        std::string lastPlayedTrack{"Nothing is playing"};
        std::string playbackState{"Stopped"};

        std::unordered_map<char, Command> commands{};
        View currentView = View::Songs;

        ftxui::Component songsScreen;
        ftxui::Component playlistsScreen;
        ftxui::Component albumsScreen;
        ftxui::Component settingsScreen;

        std::string searchQuery;
        bool searching = false;

        void initializeCommands();
        bool handleEvent(ftxui::Event event);

        void runUILoop();
        void requestStop();
        
        void reloadSongs();
        void sortSongsAlphabetically();
        void filterSongs();
        void notifyAppClose();;

        ftxui::Component renderSongsScreen();
        ftxui::Component renderPlaylistsScreen();
        ftxui::Component renderAlbumsScreen();
        ftxui::Component renderSettingsScreen();

        ftxui::Element buildTabBar() const;

        int selectedTab = 0;
        int activeComponent = 1;
        ftxui::Component tabs;
    };

    void PlayerUI::Impl::filterSongs(){

        std::lock_guard lock{libraryMutex};

        displayOrder.clear();

        auto normalize = [](std::string_view string){

            std::string result{};
            result.reserve(string.size());

            for(unsigned char c : string){

                result.push_back(static_cast<char>(std::tolower(c)));
            }

            return result;
        };

        const auto query = normalize(searchQuery);

        for(std::size_t x = 0; x < songs.size(); x ++){

            const auto title = normalize(songs[x].title);

            if(title.find(query) != std::string::npos) displayOrder.push_back(x);
        }

        songLabels.clear();
        songLabels.reserve(displayOrder.size());

        for(const auto index : displayOrder){

            songLabels.push_back(songs[index].title);
        }

        selectedSong = 0;

        if(running.load()) screen.PostEvent(ftxui::Event::Custom);
    }

    void PlayerUI::Impl::sortSongsAlphabetically(){

        std::lock_guard lock{libraryMutex};

        if(songs.empty() || displayOrder.empty()) return;

        const auto selectedID = songs[displayOrder[selectedSong]].id;

        std::sort(displayOrder.begin(), displayOrder.end(), [this](std::size_t a, std::size_t b){

            return songs[a].title < songs[b].title;
        });

        songLabels.clear();
        songLabels.reserve(displayOrder.size());

        for(const auto index : displayOrder){

            songLabels.push_back(songs[index].title);
        }

        const auto it = std::find_if(displayOrder.begin(), displayOrder.end(),[&](std::size_t index){

            return songs[index].id == selectedID;
        });

        if(it != displayOrder.end()) selectedSong = static_cast<int>(std::distance(displayOrder.begin(), it));

        if(running.load()) screen.PostEvent(ftxui::Event::Custom);
    }

    ftxui::Element PlayerUI::Impl::buildTabBar() const{

        static constexpr std::array<std::string_view, 4> tabs{"Songs", "Playlists", "Albums", "Settings"};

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

            if(event == ftxui::Event::Tab) {

                selectedTab = (selectedTab + 1) % 4;

                return true;
            }

            return handleEvent(event);
        });
                
        refreshThread = std::jthread([this](std::stop_token token){

            while(!token.stop_requested() && running.load()){

                std::this_thread::sleep_for(std::chrono::milliseconds{50});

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

    void PlayerUI::Impl::reloadSongs(){

        auto fetched = library.getAllSongs();

        {
            std::lock_guard lock{libraryMutex};

            songs = std::move(fetched);

            displayOrder.resize(songs.size());

            std::iota(displayOrder.begin(), displayOrder.end(), 0);

            songLabels.clear();
            songLabels.reserve(displayOrder.size());

            for(const auto index: displayOrder){

                songLabels.push_back(songs[index].title);
            }

            selectedSong = 0;
        }

        if(running.load()) screen.PostEvent(ftxui::Event::Custom);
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

        impl->initializeCommands();
        
        impl->songsScreen = impl->renderSongsScreen();
        impl->playlistsScreen = impl->renderPlaylistsScreen();
        impl->albumsScreen = impl->renderAlbumsScreen();
        impl->settingsScreen = impl->renderSettingsScreen();

        impl->tabs = ftxui::Container::Tab({impl->songsScreen, impl->playlistsScreen, impl->albumsScreen, impl->settingsScreen}, &impl->selectedTab);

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

    void PlayerUI::Impl::initializeCommands(){

        commands = {

            {Controls::Playback::Pause, [this]{

                player.pause();

                playbackState = "Paused";
            }},

            {Controls::Playback::Resume, [this]{

                player.resume();

                playbackState = "Now Playing";
            }},

            {Controls::Playback::Stop, [this]{

                player.stop();

                playbackState = "Stopped";
            }},

            // Audio
            {Controls::Audio::VolumeDown, [this]{

                player.decreaseVolume(0.1f);
            }},

            {Controls::Audio::VolumeUp, [this]{

                player.increaseVolume(0.1f);
            }},

            {Controls::Audio::PitchDown, [this]{

                player.decreasePitch(0.1f);
            }},

            {Controls::Audio::PitchUp, [this]{

                player.increasePitch(0.1f);
            }},

            {Controls::Audio::PanLeft, [this]{

                player.panLeft(0.1f);
            }},

            {Controls::Audio::PanRight, [this]{

                player.panRight(0.1f);
            }},

            {Controls::Application::Reload, [this]{

                reloadSongs();
            }},

            {Controls::Application::Quit, [this]{

                requestStop();
            }},
            {Controls::Audio::Mute, [this]{

                player.decreaseVolume(1000);
            }},    
            {Controls::Application::Sort, [this]{

                sortSongsAlphabetically();
            }},
        };
    }

    ftxui::Component PlayerUI::Impl::renderSongsScreen(){

        auto menuOption = ftxui::MenuOption::Vertical();
        
        menuOption.on_enter = [this]{

            std::lock_guard lock{libraryMutex};

            if(selectedSong >= 0 && selectedSong < static_cast<int>(displayOrder.size())){

                const auto& selected = songs[displayOrder[selectedSong]];
                
                lastPlayedTrack = selected.title;

                playbackState = "Now Playing";

                player.playTrack(selected.id);
            }
        };

        auto inputOption = ftxui::InputOption::Default();

        inputOption.on_change = [this]{

            filterSongs();
        };
        
        auto searchInput = ftxui::Input(&searchQuery, "Search songs...", inputOption);

            auto menu = ftxui::Menu(&songLabels, &selectedSong, menuOption);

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
                
                std::lock_guard lock{libraryMutex};

                auto libraryPanel = ftxui::vbox({

                    ftxui::text(std::format("Library ({} tracks)", songs.size())) | ftxui::bold,
                    ftxui::separator(),
                    searchInput->Render(),
                    ftxui::separator(),
                    songs.empty() ? ftxui::text("No songs found.") | ftxui::dim : menu->Render()
                        | ftxui::vscroll_indicator
                        | ftxui::frame
                        | ftxui::flex,}) | ftxui::border | ftxui::flex;

                auto controlsPanel = ftxui::hbox({

                    ftxui::text("[p] Pause  [r] Resume  [s] Stop [-/=] Pitch  [[/]] Pan [,/.] Volume [m] Mute [l] Reload library [space] sort [f] find [q] Quit")

                }) | ftxui::border | ftxui::flex;;
                
                auto playbackPanel = ftxui::vbox({

                    ftxui::text(std::format("Volume: {:.0f}%", volume * 100)),
                    ftxui::gauge(volume),
                    ftxui::text(std::format("Pitch: {:.2f}x", pitch)),
                    ftxui::gauge(pitchRatio),
                    ftxui::text(std::format("Pan: {}{:.0f}%", pan < 0 ? "L " : pan > 0 ? "R " : "C ", std::abs(pan) * 100)),
                    ftxui::gauge(panRatio),
                    ftxui::separator(),
                    ftxui::text(lastPlayedTrack) | ftxui::bold,
                    ftxui::separator(),
                    ftxui::text(std::format("{} / {}",formatTime(posSec),formatTime(durSec))),
                    ftxui::gauge(ratio),
                    ftxui::text(playbackState) | ftxui::dim,
                    ftxui::separator(),
            
                    }) | ftxui::border | ftxui::flex;

                    return ftxui::vbox({

                        ftxui::hbox({
                            libraryPanel | ftxui::size(ftxui::WIDTH, ftxui::EQUAL, 50),
                            playbackPanel | ftxui::flex,}) | ftxui::flex, controlsPanel | ftxui::size(ftxui::HEIGHT, ftxui::EQUAL, 3),
                    }) | ftxui::flex;
        });

        return ftxui::CatchEvent(screenComponent, [this, seekStep, searchInput, menu](ftxui::Event event){

            if(event == ftxui::Event::Tab) return true;
            
            if(event == ftxui::Event::Escape && searching){

                    searching = false;
                    activeComponent = 1;

                    menu->TakeFocus();

                    return true;
                }

            if(event == ftxui::Event::Character('f') && !searching){

                    searching = true;
                    activeComponent = 0;

                    searchInput->TakeFocus();

                    return true;
                }

            if(searching) return false;

            //Support for special depends on the terminal, this should work on most modern terminal emulators
            //shift + left
            if(event == ftxui::Event::Special("\x1B[1;2D")){

                const auto info = player.info();

                const auto target = std::max(info.position - seekStep / 5,info.position.zero());

                player.seek(target);

                return true;
            }

            //shift + right
            if(event == ftxui::Event::Special("\x1B[1;2C")){

                const auto info = player.info();

                const auto target = std::min(info.position + seekStep / 5,info.duration);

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

            return false;});
    }

    ftxui::Component PlayerUI::Impl::renderPlaylistsScreen(){

        auto playlistLabels = std::make_shared<std::vector<std::string>>();

        //Populate playlists

        auto selectedPlaylist = std::make_shared<int>(0);

        auto menu = ftxui::Menu(
            playlistLabels.get(),
            selectedPlaylist.get()
        );

        auto container = ftxui::Container::Vertical({
            menu
        });

        return ftxui::Renderer(container, [menu, playlistLabels, selectedPlaylist] {

            return ftxui::vbox({
                ftxui::text("Playlists") | ftxui::bold,
                ftxui::separator(),
                menu->Render()
                | ftxui::vscroll_indicator
                | ftxui::frame
                | ftxui::flex,

            }) | ftxui::border | ftxui::flex;
        });

    }

    ftxui::Component PlayerUI::Impl::renderAlbumsScreen(){

    return ftxui::Renderer([]{

            return ftxui::vbox({
                ftxui::text("Albums") | ftxui::bold,
                ftxui::separator(),
                ftxui::text("Coming soon...") | ftxui::dim,
            }) | ftxui::border | ftxui::flex;
        });    
    }   

    ftxui::Component PlayerUI::Impl::renderSettingsScreen(){

        return ftxui::Renderer([] {

            return ftxui::vbox({
                ftxui::text("Settings") | ftxui::bold,
                ftxui::separator(),
                ftxui::text("Audio Settings"),
                ftxui::text("Interface Settings"),}) | ftxui::border | ftxui::flex;
        });

    }

    bool PlayerUI::Impl::handleEvent(ftxui::Event event){

        if(searching) return false;

        if(event.is_character()){

            const char key = event.character()[0];

            auto it = commands.find(key);

            if(it != commands.end()){

                it->second();

                return true;
            }
        }

        return false;
    }

    void PlayerUI::Impl::notifyAppClose(){

        if(!closeNotified.exchange(true) && onClose) onClose();

    }
}
#include "roseplayer/UI/PlayerUI.hpp"
#include "roseplayer/Core/Types.hpp"
#include "roseplayer/Player/Player.hpp"
#include "roseplayer/Database/LibraryManager.hpp"
#include "roseplayer/UI/PlayerControls.hpp"
#include <ftxui/component/component.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/elements.hpp>
#include <atomic>
#include <chrono>
#include <format>
#include <thread>
#include <unordered_map>
#include <vector>
#include <functional>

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

        using Command = std::function<void()>;

        Player& player;
        LibraryManager& library;
        std::move_only_function<void()> onClose;
        std::atomic<bool> closeNotified{false};

        ftxui::ScreenInteractive screen;
        std::atomic<bool> running{false};
        std::jthread uiThread;
        std::jthread refreshThread;

        std::vector<Song> songs;
        std::vector<std::string> songLabels;
        int selectedSong = 0;
        mutable std::mutex libraryMutex;
        std::string lastPlayedTrack{"Nothing is playing"};
        std::string playbackState{"Stopped"};

        std::unordered_map<char, Command> commands{};

        void initializeCommands();
        bool handleEvent(ftxui::Event event);

        void runUILoop();
        void requestStop();
        
        void reloadSongs();

        void notifyAppClose();;
    };

    void PlayerUI::Impl::runUILoop(){

        reloadSongs();

        auto menuOption = ftxui::MenuOption::Vertical();

        menuOption.on_enter = [this]{

            std::lock_guard lock{libraryMutex};

            if(!songs.empty() && selectedSong >= 0 && selectedSong < songs.size()){

                lastPlayedTrack = songs[selectedSong].title;
                playbackState = "Now playing";
                
                player.playTrack(songs[selectedSong].id);
            }
        };

        auto menu = ftxui::Menu(&songLabels, &selectedSong, menuOption);

         auto rootContainer = ftxui::Container::Vertical({

            menu,
        });

        auto renderer = ftxui::Renderer(rootContainer, [this, menu]{

            auto info = player.info();

            const float volume = info.volume;
            const float pitch = info.pitch;
            const float pan = info.pan;

            const float volumeRatio = volume;
            const float pitchRatio = std::clamp((pitch - 0.1f) / 1.9f, 0.0f, 1.0f);
            const float panRatio = (pan + 1.0f) / 2.0f;

            const double posSec = info.position.count() / 1000.0;
            const double durSec = info.duration.count() / 1000.0;
            
            const float ratio = (durSec > 0.0) ? static_cast<float>(std::clamp(posSec / durSec, 0.0, 1.0)): 0.0f;

            std::lock_guard lock{libraryMutex};

            auto libraryPanel = ftxui::vbox({

                ftxui::text(std::format("Library ({} tracks)", songs.size())) | ftxui::bold,
                ftxui::separator(),

                songs.empty() ? ftxui::text("No songs found.") | ftxui::dim: menu->Render()
                    | ftxui::vscroll_indicator
                    | ftxui::frame
                    | ftxui::flex,}) | ftxui::border | ftxui::flex;

            auto playbackPanel = ftxui::vbox({

                ftxui::text(lastPlayedTrack),
                ftxui::text(playbackState) | ftxui::dim,
                ftxui::separator(),
                ftxui::text("Playback Progress") | ftxui::bold,
                ftxui::text(std::format("{} / {}", formatTime(posSec), formatTime(durSec))),
                ftxui::gauge(ratio),
                ftxui::separator(),
                ftxui::text("Playback Controls") | ftxui::bold,
                ftxui::text("[p] Pause  [r] Resume  [s] Stop"),
                ftxui::separator(),
                ftxui::text(std::format("Volume: {:.0f}%", volume * 100)),
                ftxui::gauge(volume),
                ftxui::text(std::format("Pitch: {:.2f}x", pitch)),
                ftxui::gauge(pitchRatio),
                ftxui::text(std::format("Pan: {}{:.0f}%", pan < 0 ? "L " : pan > 0 ? "R " : "C ", std::abs(pan) * 100)),
                ftxui::gauge(panRatio),
                ftxui::text("[m] Mute  [,/.] Volume"),
                ftxui::text("[-/=] Pitch  [[/]] Pan"),
                ftxui::separator(),
                ftxui::text("Application") | ftxui::bold,
                ftxui::text("[l] Reload library"),
                ftxui::text("[q] Quit"),

            }) | ftxui::border | ftxui::flex;

            return ftxui::hbox({

                libraryPanel | ftxui::size(ftxui::WIDTH, ftxui::EQUAL, 50),
                playbackPanel | ftxui::flex,
            }) | ftxui::flex;});

        auto component = ftxui::CatchEvent(renderer, [this](ftxui::Event event){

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

        std::vector<std::string> labels{};

        labels.reserve(fetched.size());

        for(const auto& song : fetched){

            std::string artistPart{};

            if(!song.artists.empty()) artistPart = " - Artist";

            labels.push_back(song.title + artistPart);
        }

        {
            std::lock_guard lock{libraryMutex};

            songs = std::move(fetched);

            songLabels = std::move(labels);

            if(songs.empty()){

                selectedSong = 0;

            }else if(selectedSong >= static_cast<std::size_t>(songs.size())){

                selectedSong = static_cast<int>(songs.size() - 1);
            }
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

        impl->initializeCommands();

        if(impl->running.exchange(true)) return;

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
            }}
        };
    }

    bool PlayerUI::Impl::handleEvent(ftxui::Event event){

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
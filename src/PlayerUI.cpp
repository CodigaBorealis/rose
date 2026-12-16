#include "roseplayer/UI/PlayerUI.hpp"
#include "roseplayer/Player/Player.hpp"
#include "roseplayer/Database/LibraryManager.hpp"
#include <ftxui/component/component.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/elements.hpp>
#include <atomic>
#include <chrono>
#include <format>
#include <thread>

namespace Rose{

    struct PlayerUI::Impl{

        Impl(Player& player, LibraryManager& library)
            :
            player(player),
            library(library),
            screen(ftxui::ScreenInteractive::TerminalOutput())
            {}

        ~Impl() = default;

        Player& player;
        LibraryManager& library;
        ftxui::ScreenInteractive screen;
        std::atomic<bool> running{false};
        std::jthread uiThread;
        std::jthread refreshThread;

        void runUILoop();
        void requestStop();
    };

    void PlayerUI::Impl::runUILoop(){

        auto renderer = ftxui::Renderer([this]{

        auto info = player.info();

        const double posSec = info.position.count() / 1000.0;
        const double durSec = info.duration.count() / 1000.0;

        const float ratio = (durSec > 0.0) ? static_cast<float>(std::clamp(posSec / durSec, 0.0, 1.0)) : 0.0f;

            return ftxui::vbox({
                ftxui::text("Rose") | ftxui::bold,
                ftxui::separator(),
                ftxui::text(std::format("Position: {:.2f} / {:.2f} s", posSec, durSec)),
                ftxui::gauge(ratio),
                ftxui::separator(),
                ftxui::text("[p] bgm  [k] Aoi Chou  [8] pause  [r] resume  [s] stop  [9] pitch+  [q] quit"),
            }) | ftxui::border;
        });

        auto component = ftxui::CatchEvent(renderer, [this](ftxui::Event event){

            if (event == ftxui::Event::Character('p')){

                if(auto id = library.getSongID("bgm")){

                    player.playTrack(*id);
                }

                return true;
            }

            if (event == ftxui::Event::Character('k')){

                if(auto id = library.getSongID("Aoi CHOU")){

                    player.playTrack(*id);
                }
                return true;
            }

            if(event == ftxui::Event::Character('8')){

                player.pause();
                return true;
            }

            if (event == ftxui::Event::Character('r')){

                player.resume();

                return true;
            }

            if(event == ftxui::Event::Character('s')){

                player.stop();

                return true;
            }

            if(event == ftxui::Event::Character('9')){

                player.increasePitch(0.1f);

                return true;
            }

            if(event == ftxui::Event::Character('q')){

                requestStop();
                return true;
            }
            return false;
        });

        screen.Loop(component);

        running.store(false);
        player.requestShutdown();
    }   

    void PlayerUI::Impl::requestStop(){

        if(running.exchange(false)) return;

        player.requestShutdown();
        screen.Exit();
    }

    PlayerUI::PlayerUI(Player& player, LibraryManager& library)
        :
        impl(std::make_unique<Impl>(player, library))
        {}

    PlayerUI::~PlayerUI(){

        stop();
    }

    void PlayerUI::start(){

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

}
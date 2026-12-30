#include <array>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <functional>
#include <memory>
#include <string_view>
#include <thread>
#include <ftxui/component/app.hpp>
#include <ftxui/component/component.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/elements.hpp>
#include <ftxui/dom/node.hpp>
#include <ftxui/screen/color.hpp>
#include "roseplayer/UI/PlayerUI.hpp"
#include "roseplayer/Player/Player.hpp"
#include "roseplayer/Database/LibraryManager.hpp"
#include "roseplayer/UI/KeybindRouter.hpp"
#include "roseplayer/UI/PlayerControls.hpp"
#include "roseplayer/UI/PlaylistSubsystem.hpp"
#include "roseplayer/UI/SongListModel.hpp"
#include "roseplayer/UI/SongSubsystem.hpp"
#include "roseplayer/UI/Theme.hpp"


namespace Rose{

    struct PlayerUI::Impl{

        Impl(Player& player, LibraryManager& library, std::move_only_function<void()> onClose)
            :
            player(player),
            library(library),
            onClose(std::move(onClose)),
            screen(ftxui::ScreenInteractive::Fullscreen())
            {}
        
        Player& player;
        LibraryManager& library;
        std::move_only_function<void()> onClose;
        std::atomic<bool> closeNotified{false};

        ftxui::ScreenInteractive screen;
        std::atomic<bool> running{false};
        std::jthread uiThread;
        std::jthread refreshThread;

        UI::Theme::Theme theme{UI::Theme::ROSE};
        UI::KeybindRouter globalBinds{};
        UI::SongSubsystem songsScreen{theme, library, player, screen};
        UI::PlaylistSubsystem playlistScreen{theme, player, library, screen};

        int selectedTab{0};

        ftxui::Component tabs;
        ftxui::Component settingsScreen;

        void initializeCommands();
        void runUILoop();
        void requestStop();
        void notifyAppClose();
        bool handleEvent(ftxui::Event event);
        bool isInputBlocked();

        ftxui::Component renderSettingsScreen();

        ftxui::Element buildTabBar() const;

        static constexpr std::size_t TAB_COUNT{3};

    };

    bool PlayerUI::Impl::isInputBlocked(){

        return songsScreen.model().searching;
    }

    bool PlayerUI::Impl::handleEvent(ftxui::Event event){

        if(isInputBlocked()) return false;
        
        if(event == ftxui::Event::Tab){

            selectedTab = (selectedTab + 1) % TAB_COUNT;     

            switch(selectedTab){

                case 0:
                
                    songsScreen.reload();
                    break;
            
                case 1:

                    playlistScreen.reload();
                    break;
            }

            return true;
        }

        return globalBinds.dispatch(event, false);

    }

    ftxui::Element PlayerUI::Impl::buildTabBar() const{

        static constexpr std::array<std::string_view, TAB_COUNT> tabs{"Songs", "Playlists", "Settings"};

        ftxui::Elements tabItems;

        tabItems.reserve(tabs.size() * 2);

        for(std::size_t x = 0; x < tabs.size(); ++x){
            
            auto label = ftxui::text(std::string(tabs[x]));

            if(x == selectedTab){

                label = label | ftxui::bold | ftxui::inverted | ftxui::color(theme.selected);

            }else{

                label = label | ftxui::dim | ftxui::color(theme.muted);
            }

            tabItems.push_back(std::move(label));

            if(x + 1 < tabs.size())  tabItems.push_back(ftxui::text("  |  ")  | ftxui::color(theme.border));
        
        }

        return ftxui::hbox(std::move(tabItems)) | ftxui::border | ftxui::color(theme.border); 
    };

    void PlayerUI::Impl::runUILoop(){

        auto outerContainer = ftxui::Container::Vertical({tabs});

        auto root = ftxui::Renderer(outerContainer, [this]{

            return ftxui::vbox({
                
                buildTabBar(),
                tabs->Render() | ftxui::flex,
                
            })| ftxui::flex | ftxui::bgcolor(theme.background);
        
        });

        auto component = ftxui::CatchEvent(root, [this](ftxui::Event event) -> bool{

                return handleEvent(event);
            }
        );
                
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

        impl->songsScreen.initialize();
        impl->playlistScreen.initialize();

        impl->initializeCommands();
        
        impl->settingsScreen = impl->renderSettingsScreen();

        impl->tabs = ftxui::Container::Tab({impl->songsScreen.render(), impl->playlistScreen.render(), impl->settingsScreen}, &impl->selectedTab);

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

    ftxui::Component PlayerUI::Impl::renderSettingsScreen(){

        return ftxui::Renderer([this] {

            return ftxui::vbox({
                ftxui::text("Coming soon...") | ftxui::bold | ftxui::color(theme.primary),
            }) | ftxui::border | ftxui::flex | ftxui::color(theme.border);
        });

    }

    void PlayerUI::Impl::notifyAppClose(){

        if(!closeNotified.exchange(true) && onClose) onClose();

    }

    void PlayerUI::Impl::initializeCommands(){

        globalBinds.bind(UI::Controls::Application::QUIT, [this]{requestStop();});

    }

}
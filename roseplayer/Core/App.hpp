#pragma once
#include "roseplayer/Database/LibraryManager.hpp"
#include "roseplayer/Core/Bootstrap.hpp"
#include "roseplayer/Player/Player.hpp"
#include "roseplayer/UI/PlayerUI.hpp"
#include <condition_variable>
#include <filesystem>
#include <mutex>

namespace Rose{

    class App{

        public:

        App(const App&) = delete;
        App& operator=(const App&) = delete;
        App(App&&) = delete;
        App& operator=(App&&) = delete;

        explicit App(const BootstrapData& bootstrapData)
            :
            bootstrapData(bootstrapData),
            library(bootstrapData.databaseFile()),
            player(library),
            ui(player, library, [this]{

                onUIClosed();
            })
            {}

        ~App(){

            requestStop();
            player.shutdown();
        }

        void initializeUserLibrary();
        int run();
        void requestStop();

        private:

        void onUIClosed();

        BootstrapData bootstrapData;
        LibraryManager library;
        Player player;
        PlayerUI ui;

        std::mutex stateMutex;
        std::condition_variable stopCv;
        bool running{false};
        bool stopRequested{false};
    };

}
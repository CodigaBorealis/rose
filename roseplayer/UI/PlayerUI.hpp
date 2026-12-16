#pragma once
#include <memory>

namespace Rose{
    
    class Player;
    class LibraryManager;

    class PlayerUI{

        public:

        PlayerUI(const PlayerUI&) = delete;
        PlayerUI& operator=(const PlayerUI&) = delete;

        PlayerUI(Player& player, LibraryManager& library);
        ~PlayerUI();

        void start();
        void requestStop();
        void stop();
        bool isRunning() const noexcept;
        private:

        struct Impl;

        std::unique_ptr<Impl> impl;


    };

}
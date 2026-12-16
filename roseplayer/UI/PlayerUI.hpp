#pragma once
#include <functional>
#include <memory>

namespace Rose{
    
    class Player;
    class LibraryManager;

    class PlayerUI{

        public:

        PlayerUI(const PlayerUI&) = delete;
        PlayerUI& operator=(const PlayerUI&) = delete;

        using CloseCallback = std::move_only_function<void()>;
        
        PlayerUI(Player& player, LibraryManager& library, CloseCallback onClose = {});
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
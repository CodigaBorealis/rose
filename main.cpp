#include "roseplayer/Core/Types.hpp"
#include "roseplayer/Database/LibraryManager.hpp"
#include "roseplayer/Database/SqliteHelpers.hpp"
#include "roseplayer/Database/LibraryManager.hpp"
#include "roseplayer/Player/Player.hpp"
#include "roseplayer/UI/PlayerUI.hpp"
#include <iostream>
#include <thread>
#include <atomic>
#include <chrono>

int main(){

    Rose::LibraryManager manager{"/home/xd/Downloads"};

    manager.addSong("/home/xd/Downloads/bgm.ogg");
    manager.addSong("/home/xd/Downloads/Aoi Chou.mp3");

    Rose::Player player{manager};
    Rose::PlayerUI ui{player, manager};

    ui.start();

    while(ui.isRunning()){

        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }

    ui.stop();
    player.join();

    return 0;
}
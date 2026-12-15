#include "roseplayer/Core/Types.hpp"
#include "roseplayer/Database/LibraryManager.hpp"
#include "roseplayer/Database/SqliteHelpers.hpp"
#include "roseplayer/Database/LibraryManager.hpp"
#include "roseplayer/Player/Player.hpp"
#include <iostream>
#include <thread>
#include <atomic>
#include <chrono>

int main(){

    Rose::LibraryManager manager{"/home/xd/Downloads"};

    manager.addSong("/home/xd/Downloads/bgm.ogg");
    manager.addSong("/home/xd/Downloads/Aoi Chou.mp3");

    Rose::Player player{manager};

    std::atomic<bool> running{true};

    std::thread inputThread([&] {

        while(running) {

            char command;
            std::cin >> command;

            switch(command) {

                case 'p':
                    player.playTrack(*manager.getSongID("bgm"));
                    break;

                case 'r':
                    player.resume();
                    break;

                case 's':
                    player.stop();
                    break;

                case 'k':
                    player.playTrack(*manager.getSongID("Aoi CHOU"));
                    break;

                case '9':
                    player.increasePitch(0.1);
                    break;

                case '8':
                    player.pause();
                    break;

                case 'q':
                    running = false;
                    player.requestShutdown();
                    break;
            }
        }
    });

    while(running) {

        auto info = player.info();

        std::cout
            << "\rPosition: "
            << info.position.count() / 1000.0
            << " / "
            << info.duration.count() / 1000.0
            << " seconds"
            << std::flush;

        std::this_thread::sleep_for(
            std::chrono::milliseconds(10)
        );
    }

    inputThread.join();
    player.join();

    return 0;
}
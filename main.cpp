#include "roseplayer/Player/Player.hpp"
#include <iostream>
#include <thread>
#include <atomic>
#include <chrono>

int main(){

    Rose::Player player{"/home/xd/Downloads"};

    std::atomic<bool> running{true};

    player.play("/home/xd/Downloads/bgm.ogg");

    std::thread inputThread([&] {

        while (running) {

            char command;
            std::cin >> command;

            switch (command) {

                case 'p':
                    player.pause();
                    break;

                case 'r':
                    player.resume();
                    break;

                case 's':
                    player.stop();
                    break;

                case 'q':
                    running = false;
                    break;
                
                case 'k':

                    player.play("/home/xd/Downloads/Aoi Chou.mp3");

                case '9':

                    player.increasePitch(0.1);

                
            }
        }
    });

    while(running){

        player.update();

        auto info = player.info();

        std::cout<< "\rPosition: " << info.position.count() / 1000.0 << " / " << info.duration.count() / 1000.0 << " seconds" << std::flush;

        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    inputThread.join();

    return 0;
}
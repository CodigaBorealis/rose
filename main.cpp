#include "roseplayer/Player/PlaybackBackend.hpp"
#include <iostream>
#include <thread>
#include <atomic>
#include <chrono>

int main(){

    Rose::PlaybackBackend player{};

    std::atomic<bool> running{true};

    player.playTrack("/home/xd/Downloads/bgm.ogg");

    std::thread inputThread([&] {

        while (running) {

            char command;
            std::cin >> command;

            switch (command) {

                case 'p':
                    player.pauseCurrent();
                    break;

                case 'r':
                    player.unpauseCurrent();
                    break;

                case 's':
                    player.stopCurrent();
                    break;

                case 'q':
                    running = false;
                    break;
                
                case 'k':

                    player.playTrack("/home/xd/Downloads/bgm.ogg");
            }
        }
    });

    while(running){

        player.update();

        auto info = player.getPlaybackInfo();

        std::cout<< "\rPosition: " << info.position.count() / 1000.0 << " / " << info.duration.count() / 1000.0 << " seconds" << std::flush;

        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    inputThread.join();

    return 0;
}
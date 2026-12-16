#include "roseplayer/Core/App.hpp"

namespace Rose{

    void App::seedDefaultLibrary(){

        library.addSong("/home/xd/Downloads/bgm.ogg");
        library.addSong("/home/xd/Downloads/Aoi Chou.mp3");
    }

    int App::run(){

        {
            std::lock_guard lock{stateMutex};
            if (running || stopRequested) return 0;
            running = true;
        }

        ui.start();

        {
            std::unique_lock lock{stateMutex};
            stopCv.wait(lock, [this]{

                return !running || stopRequested;
            });
        }

        ui.stop();
        player.shutdown();

        return 0;

    }

    void App::requestStop(){

        std::lock_guard lock{stateMutex};

        if(stopRequested) return;
        
        stopRequested = true;

        running = false;
    
        ui.requestStop();

        player.requestShutdown();

        stopCv.notify_all();

    }




}
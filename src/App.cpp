#include "roseplayer/Core/App.hpp"
#include <cstddef>
#include <stdexcept>

namespace Rose{

    void App::initializeUserLibrary(){

        std::size_t addedTracks{0};
        std::string error{};

        if(!library.scanUserLibrary(bootstrapData.includePathsFile(), &addedTracks, &error)) throw std::runtime_error("Could not initialize the music library: " + error + "\n");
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

    void App::onUIClosed(){

        {

            std::lock_guard lock{stateMutex};

            running = false;
            stopRequested = true;
        }

        stopCv.notify_all();
    }
}
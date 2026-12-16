#include "roseplayer/Core/App.hpp"
#include "roseplayer/Database/LibraryManager.hpp"
#include "roseplayer/Database/LibraryManager.hpp"
#include "roseplayer/Player/Player.hpp"
#include "roseplayer/UI/PlayerUI.hpp"
#include <thread>
#include <chrono>

int main(){

    Rose::App app{"Library"};
    app.seedDefaultLibrary();
    return app.run();
}
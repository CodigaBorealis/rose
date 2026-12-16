#include "roseplayer/Core/App.hpp"

namespace Rose{

    bool bootstrap();
}

int main(){

    if(!Rose::bootstrap()) return 1;

    Rose::App app{};
    app.initializeUserLibrary();
    return app.run();
}
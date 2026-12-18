#include "roseplayer/Core/App.hpp"

int main(){

    auto bootstrapData = Rose::bootstrap();

    if(!bootstrapData) return 1;

    Rose::App app{*bootstrapData};
    app.initializeUserLibrary();
    return app.run();
}
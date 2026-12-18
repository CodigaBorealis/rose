#pragma once

namespace Rose::UI::Controls{

        namespace Playback{

        constexpr char PAUSE = 'p';
        constexpr char RESUME = 'r';
        constexpr char STOP = 's';
    }

    namespace Audio{

        constexpr char MUTE = 'm';
        constexpr char VOLUME_DOWN = ',';
        constexpr char VOLUME_UP = '.';
        constexpr char PITCH_DOWN = '-';
        constexpr char PITCH_UP = '=';
        constexpr char PAN_LEFT = '[';
        constexpr char PAN_RIGHT = ']';
    }

    namespace Application{

        constexpr char RELOAD = 'l';
        constexpr char QUIT = 'q';
        constexpr char SORT = 'k';
        constexpr char RANDOM = 'K';

    }

    namespace Playlist{

        constexpr char CREATE = 'n';

    }

}
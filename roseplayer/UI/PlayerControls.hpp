#pragma once

namespace Rose::UI::Controls{

        namespace SongScreen{

            constexpr char PAUSE = 'p';
            constexpr char RESUME = 'r';
            constexpr char STOP = 's';
            constexpr char MUTE = 'm';
            constexpr char VOLUME_DOWN = ',';
            constexpr char VOLUME_UP = '.';
            constexpr char PITCH_DOWN = '-';
            constexpr char PITCH_UP = '=';
            constexpr char PAN_LEFT = '[';
            constexpr char PAN_RIGHT = ']';
            constexpr char SORT_ALPHABETICALLY = 'k';
            constexpr char SORT_RANDOMLY = 'K';
            constexpr char SEARCH = 'f';
            
            constexpr const char* SEEK_LEFT = "\x1B[1;2D";
            constexpr const char* SEEK_RIGHT = "\x1B[1;2C";

        
        }

        namespace PlaylistScreen{

            constexpr char CREATE = 'n';


    }

    namespace Application{

        constexpr char QUIT = 'q';
    }
}
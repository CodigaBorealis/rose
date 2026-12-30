#include "roseplayer/Core/Types.hpp"
#include "roseplayer/UI/PlayerControls.hpp"
#include "roseplayer/UI/SongSubsystem.hpp"
#include "roseplayer/Player/Player.hpp"
#include "roseplayer/UI/Theme.hpp"
#include "roseplayer/Utils/StringUtils.hpp"
#include "roseplayer/Database/LibraryManager.hpp"
#include <ftxui/component/event.hpp>

namespace Rose::UI{

    void SongSubsystem::buildScreen(){

        auto menuOption = ftxui::MenuOption::Vertical();
    
        menuOption.on_enter = [this]{

            if(const auto selected = songList.currentSong()){

                lastPlayedTrack = selected->title;
                playbackState = "Playing";
                player.playTrack(selected->id);

            }
        };

        auto inputOption = ftxui::InputOption::Default();

        inputOption.on_change = [this]{

            songList.filter();
            screen.PostEvent(ftxui::Event::Custom);
        
        };

        auto searchInput = ftxui::Input(&songList.searchQuery, "Search songs...", inputOption) | ftxui::color(theme.muted);

        auto menu = ftxui::Menu(&songList.labels, &songList.selectedIndex, menuOption) | ftxui::color(theme.foreground);

        auto container = ftxui::Container::Tab({

            searchInput,
            menu

        }, &activeComponent);

        constexpr auto seekStep = std::chrono::milliseconds{5000};

        screenComponent = ftxui::Renderer(container, [this, menu, searchInput]{

        auto info = player.info();

            const float volume = info.volume;
            const float pitch = info.pitch;
            const float pan = info.pan;

            const float pitchRatio = std::clamp((pitch - 0.1f) / 1.9f, 0.0f, 1.0f);
            const float panRatio = (pan + 1.0f) / 2.0f;

            const double posSec = info.position.count() / 1000.0;
            const double durSec = info.duration.count() / 1000.0;
            const float ratio = durSec > 0.0 ? static_cast<float>(std::clamp(posSec / durSec, 0.0, 1.0)) : 0.0f;

            const std::size_t totalSongs = songList.totalCount();

            auto libraryPanel = ftxui::vbox({
                ftxui::text(std::format("Library ({} tracks)", totalSongs)) | ftxui::bold | ftxui::color(theme.primary),
                ftxui::separator(),
                searchInput->Render(),
                ftxui::separator(),
                totalSongs == 0 ? (ftxui::text("No songs found.") | ftxui::dim | ftxui::color(theme.muted)) : (menu->Render() | ftxui::vscroll_indicator | ftxui::frame | ftxui::flex),

            }) | ftxui::border | ftxui::flex | ftxui::color(theme.border);

            const bool isPlaying = (info.status == PlaybackStatus::Playing);

            if(info.pcmFrames && !info.pcmFrames->empty() && isPlaying) visualizer.updateFromPCM(*info.pcmFrames);
            
            auto playbackPanel = ftxui::vbox({

                ftxui::text(lastPlayedTrack) | ftxui::bold | ftxui::color(theme.primary),
                ftxui::text(std::format("{} / {}", Utils::formatTime(posSec), Utils::formatTime(durSec))) | ftxui::color(theme.muted),
                ftxui::gauge(ratio) | ftxui::color(theme.primary),
                ftxui::text(playbackState) | ftxui::dim | ftxui::color(theme.secondary),
                ftxui::separator(),
                visualizer.render(isPlaying) | ftxui::flex | ftxui::color(theme.visualizer),
                ftxui::separator(),
                ftxui::text(std::format("Volume: {:.0f}%", volume * 100)) | ftxui::color(theme.foreground),
                ftxui::gauge(volume) | ftxui::color(theme.secondary),
                ftxui::text(std::format("Pitch: {:.2f}x", pitch)) | ftxui::color(theme.foreground),
                ftxui::gauge(pitchRatio) | ftxui::color(theme.secondary),
                ftxui::text(std::format("Pan: {}{:.0f}%", pan < 0 ? "L " : pan > 0 ? "R " : "C ", std::abs(pan) * 100)) | ftxui::color(theme.foreground),
                ftxui::gauge(panRatio) | ftxui::color(theme.secondary),
            }) | ftxui::border | ftxui::color(theme.border) |ftxui::flex;

            auto middleSplit = ftxui::hbox({

            libraryPanel | ftxui::size(ftxui::WIDTH, ftxui::EQUAL, 50),
            playbackPanel | ftxui::flex,
            }) | ftxui::flex;

            //Compiler panics if you put this directly inside the controlsPanel text
            const auto controlsText = std::format(
                "Pause [{}] Stop [{}] Pitch [{}/{}] Pan [{}/{}] Volume [{}/{}] Mute [{}] Sort [{}] Shuffle [{}] Search [{}] Reload [{}]",
                Controls::SongScreen::PAUSE,
                Controls::SongScreen::STOP,
                Controls::SongScreen::PITCH_DOWN,
                Controls::SongScreen::PITCH_UP,
                Controls::SongScreen::PAN_LEFT,
                Controls::SongScreen::PAN_RIGHT,
                Controls::SongScreen::VOLUME_DOWN,
                Controls::SongScreen::VOLUME_UP,
                Controls::SongScreen::MUTE,
                Controls::SongScreen::SORT_ALPHABETICALLY,
                Controls::SongScreen::SORT_RANDOMLY,
                Controls::SongScreen::SEARCH,
                Controls::SongScreen::RELOAD);

            auto controlsPanel = ftxui::hbox({

                ftxui::text(controlsText) | ftxui::color(theme.accent)
                | ftxui::vscroll_indicator | ftxui::frame | ftxui::flex | ftxui::color(theme.accent),
            }) | ftxui::border | ftxui::color(theme.border) | ftxui::size(ftxui::HEIGHT, ftxui::EQUAL, 3);

            return ftxui::vbox({
                std::move(middleSplit),
                std::move(controlsPanel),
            }) | ftxui::flex;
        });

        screenComponent = ftxui::CatchEvent(screenComponent, [this, seekStep, searchInput, menu](ftxui::Event event){

            if(event == ftxui::Event::Escape && songList.searching){

                    songList.searching = false;
                    activeComponent = 1;
                    menu->TakeFocus();
                    return true;
                }

                if(songList.searching) return false;
                
                if(event == ftxui::Event::Character(Controls::SongScreen::SEARCH)){

                    songList.searching = true;
                    activeComponent = 0;
                    searchInput->TakeFocus();
                    return true;
                }

                if(event == ftxui::Event::Tab) return true;
                
                if(event == ftxui::Event::Character(Controls::SongScreen::PAUSE)){
                    player.pause();
                    playbackState = "Paused";
                    return true;
                }

                if(event == ftxui::Event::Character(Controls::SongScreen::STOP)){

                    player.stop();
                    playbackState = "Stopped";
                    return true;
                }

                if(event == ftxui::Event::Character(Controls::SongScreen::VOLUME_DOWN)){

                    player.decreaseVolume(0.1f);

                    return true;
                }

            if(event == ftxui::Event::Character(Controls::SongScreen::VOLUME_UP)){

                player.increaseVolume(0.1f);

                return true;
            }

            if(event == ftxui::Event::Character(Controls::SongScreen::PITCH_DOWN)){

                player.decreasePitch(0.1f);

                return true;
            }
             if(event == ftxui::Event::Character(Controls::SongScreen::PITCH_UP)){

                player.increasePitch(0.1f);

                return true;
            }

            if(event == ftxui::Event::Character(Controls::SongScreen::PAN_LEFT)){

                player.panLeft(0.1f);

                return true;
            }

            if(event == ftxui::Event::Character(Controls::SongScreen::PAN_RIGHT)){

                player.panRight(0.1f);

                return true;
            }

            if(event == ftxui::Event::Character(Controls::SongScreen::MUTE)){

                player.decreaseVolume(1000.f);

                return true;
            }

            if(event == ftxui::Event::Character(Controls::SongScreen::SORT_ALPHABETICALLY)){

                songList.sortSongsAlphabetically();

                return true;
            }
            
            if(event == ftxui::Event::Character(Controls::SongScreen::SORT_RANDOMLY)){

                songList.sortSongsRandomly();

                return true;
            }

            if(event == ftxui::Event::Tab) return true;

            if(event == ftxui::Event::Escape && songList.searching){
                
                songList.searching = false;

                activeComponent = 1;

                menu->TakeFocus();

                return true;
            }

            if(event == ftxui::Event::Character(Controls::SongScreen::SEARCH) && !songList.searching){

                songList.searching = true;

                activeComponent = 0;

                searchInput->TakeFocus();

                return true;
            }

            if(songList.searching) return false;

            if(event == ftxui::Event::Special(Controls::SongScreen::SEEK_LEFT)){

                const auto info = player.info();

                const auto target = std::max(info.position - seekStep / 5, info.position.zero());

                player.seek(target);

                return true;
            }

            if(event == ftxui::Event::Special(Controls::SongScreen::SEEK_RIGHT)){

                const auto info = player.info();

                const auto target = std::min(info.position + seekStep / 5, info.duration);

                player.seek(target);

                return true;
            }

            if(event == ftxui::Event::ArrowLeft){

                const auto info = player.info();

                const auto target = std::max(info.position - seekStep, info.position.zero());

                player.seek(target);

                return true;
            }

            if(event == ftxui::Event::ArrowRight){

                const auto info = player.info();

                const auto target = std::min(info.position + seekStep, info.duration);

                player.seek(target);
                
                return true;
            }

            return false;
        });

    }

    void SongSubsystem::initialize(){
        
        reload();
        buildScreen();

    }

    void SongSubsystem::reload(){

        auto fetched = library.getAllSongs();

        songList.setSongs(std::move(fetched));
        
        screen.PostEvent(ftxui::Event::Custom);

    }

    const ftxui::Component& SongSubsystem::render() const{
        
        return screenComponent;
    }

    SongListModel& SongSubsystem::model() noexcept{

        return songList;
    }
}
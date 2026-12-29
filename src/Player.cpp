#include "roseplayer/Player/Player.hpp"
#include "roseplayer/Database/LibraryManager.hpp"
#include <chrono>
#include <deque>
#include <filesystem>

namespace Rose{

    void Player::requestShutdown(){

        {
            std::lock_guard lock{mutex};
            
            shuttingDown = true;
        }

        condition.notify_all();
    }

    void Player::join(){
        
        std::lock_guard lock{lifecycleMutex};

        if(worker.joinable()) worker.join();
    }

    void Player::shutdown(){

        requestShutdown();
        join();
    }   

    PlaybackInfo Player::info() const{

        std::lock_guard lock{infoMutex};

        return playbackInfo;
    }

    void Player::queue(PlayerCommand command){

        std::lock_guard lock{mutex};

        if(shuttingDown) return;

        commands.push_back(std::move(command));

        condition.notify_one();
    }

    void Player::workerLoop(){

        while(true){

            std::deque<PlayerCommand> pendingCommands{};

            {
                std::unique_lock lock{mutex};

                condition.wait_for(lock, std::chrono::milliseconds{10}, [this]{

                        return shuttingDown || !commands.empty();
                    });

                if(shuttingDown && commands.empty()) break;

                pendingCommands.swap(commands);
            }
            
            for(const auto& command : pendingCommands){

                switch(command.type){
                    //Im not proud of this
                case PlayerCommandType::Play:

                    if(!backend.isCurrentTrack(command.filepath)){

                        if(decoder.open(command.filepath)){
                        
                            backend.playTrack(decoder);

                            break;
                        }
                    }
                    
                    resume();

                    break;

                case PlayerCommandType::Pause:

                    backend.pauseCurrent();

                    break;

                case PlayerCommandType::Resume:

                    backend.unpauseCurrent();

                    break;

                case PlayerCommandType::Stop:

                    backend.stopCurrent();

                    break;

                case PlayerCommandType::IncreaseVolume:

                    backend.setVolume(backend.getVolume() + command.value);

                    break;

                case PlayerCommandType::DecreaseVolume:

                    backend.setVolume(backend.getVolume() - command.value);

                    break;

                case PlayerCommandType::SetVolume:

                    backend.setVolume(command.value);

                    break;

                case PlayerCommandType::IncreasePitch:

                    backend.setPitch(backend.getPitch() + command.value);

                    break;

                case PlayerCommandType::DecreasePitch:

                    backend.setPitch(backend.getPitch() - command.value);

                    break;

                case PlayerCommandType::SetPitch:

                    backend.setPitch(command.value);

                    break;

                case PlayerCommandType::PanLeft:

                    backend.setPan(backend.getPan() - command.value);

                    break;

                case PlayerCommandType::PanRight:

                    backend.setPan(backend.getPan() + command.value);

                    break;

                case PlayerCommandType::SetPan:

                    backend.setPan(command.value);
                    break;

                case PlayerCommandType::Seek:

                    backend.seek(command.value);
                    break;
                }
            }

            backend.update();
            
            auto frames = std::make_shared<const std::vector<float>>(backend.consumePcmFrames(2048));
            {
                std::lock_guard lock{infoMutex};

                playbackInfo = backend.getPlaybackInfo();
                playbackInfo.pcmFrames = std::move(frames);

            }
        }
    }

    void Player::increaseVolume(float ammount){

        queue({PlayerCommandType::IncreaseVolume, {}, ammount});
    }

    void Player::decreaseVolume(float ammount){

        queue({PlayerCommandType::DecreaseVolume, {}, ammount});

    }

    void Player::increasePitch(float ammount){

        queue({PlayerCommandType::IncreasePitch, {}, ammount});

    }

    void Player::decreasePitch(float ammount){

        queue({PlayerCommandType::DecreasePitch, {}, ammount});

    }

    void Player::resetPitch(){

        queue({PlayerCommandType::SetPitch, {}, 1.0f});

    }

    void Player::panLeft(float ammount){

        queue({PlayerCommandType::PanLeft, {}, ammount});

    }

    void Player::panRight(float ammount){

        queue({PlayerCommandType::PanRight, {}, ammount});

    }

    void Player::resetPan(){

        queue({PlayerCommandType::SetPan, {}, 0.0f});

    }

    void Player::playTrack(SongID id, std::size_t version){

        auto songData = libraryManager.getSong(id);

        if(!songData) return;

        if(version >= songData->audioFiles.size()) return;

        const auto& path = songData->audioFiles[version].path;

        if(path.empty() || !std::filesystem::exists(path)) return;

        queue({PlayerCommandType::Play, path});
    }

    void Player::pause(){

        queue({PlayerCommandType::Pause});
    }

    void Player::resume(){

        queue({PlayerCommandType::Resume});
    }

    void Player::stop(){

        queue({PlayerCommandType::Stop});
    }  

    void Player::seek(std::chrono::milliseconds position){
        
        //miniaudio uses seconds not miliseconds
        queue({PlayerCommandType::Seek, {}, std::chrono::duration<float>(position).count()});
    }

}
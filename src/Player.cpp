#include "roseplayer/Player/Player.hpp"
#include "roseplayer/Core/Types.hpp"
#include <cstddef>
#include <deque>
#include <mutex>

namespace Rose{

    void Player::play(SongID song, std::size_t version){

        auto songData = database.getSongData(song);

        if(!songData) return;

        if(version >= songData->audioFiles.size()) return;

        const auto& audioPath = songData->audioFiles[version].path;

        if(audioPath.empty() || !std::filesystem::exists(audioPath)) return;

        queue({PlayerCommandType::Play, std::move(audioPath)});
    }

    void Player::play(std::filesystem::path file){

        if(file.empty() || !std::filesystem::exists(file)) return;

        queue({PlayerCommandType::Play, std::move(file)});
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

    void Player::queue(PlayerCommand command){

        std::lock_guard lock(mutex);

        commands.push_back(std::move(command));
    }

    void Player::workerLoop(std::stop_token stopToken){

        while(!stopToken.stop_requested()){

            std::deque<PlayerCommand> pendingCommands{};
            
            std::unique_lock lock{mutex};

            condition.wait_for(lock, stopToken, std::chrono::milliseconds(10), [this]{

                return !commands.empty();
            });
            
            if(stopToken.stop_requested()) break;

            pendingCommands.swap(commands);

            for(const auto& command : pendingCommands){

                switch(command.type){

                    case PlayerCommandType::Play: 

                        backend.releaseCurrentSound();

                        if(decoder.open(command.filepath)) backend.playTrack(decoder);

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
                }                
            }

            backend.update();
        }
    }

    PlaybackInfo Player::info(){

        return backend.getPlaybackInfo();
    }

    void Player::update(){

        backend.update();
    }

    
    void Player::increaseVolume(float ammount){

        backend.setVolume(backend.getVolume() + ammount);
    }

    void Player::decreaseVolume(float ammount){

        backend.setVolume(backend.getVolume() - ammount);

    }
    
    void Player::increasePitch(float ammount){

        backend.setPitch(backend.getPitch() + ammount);

    }

    void Player::decreasePitch(float ammount){

        backend.setPitch(backend.getPitch() - ammount);

    }

    void Player::resetPitch(){

        backend.setPitch(1.0);
    }


    void Player::panLeft(float ammount){

        backend.setPan(backend.getPan() + ammount);
    }

    void Player::panRight(float ammount){

        backend.setPan(backend.getPan() - ammount);
    }

    void Player::resetPan(){

        backend.setPan(0);
    }

}
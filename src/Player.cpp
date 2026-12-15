#include "roseplayer/Player/Player.hpp"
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

    void Player::pause(){

        queue({PlayerCommandType::Stop});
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
            
            pendingCommands.swap(commands);

            for(const auto& command : pendingCommands){

                switch(command.type){

                    case PlayerCommandType::Play: 

                        backend.playTrack(command.filepath);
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

}
#include "roseplayer/UI/KeybindRouter.hpp"
#include <ftxui/component/event.hpp>

namespace Rose::UI{

    void KeybindRouter::bind(char key, Action action){

        bindings[key] = std::move(action);
    }

    bool KeybindRouter::dispatch(const ftxui::Event& event, bool blocked){

        if(blocked || !event.is_character()) return false;

        const auto& chars = event.character();

        if(chars.empty()) return false;

        auto it = bindings.find(chars[0]);

        if(it == bindings.end()) return false;

        it->second();

        return true;
    }

}
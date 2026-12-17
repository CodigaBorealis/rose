#pragma once

#include <functional>
#include <unordered_map>

namespace ftxui{

    struct Event;
}

namespace Rose::UI{

    struct KeybindRouter{

        using Action = std::move_only_function<void()>;

        std::unordered_map<char, Action> bindings{};

        void bind(char key, Action action);
        bool dispatch(const ftxui::Event& event, bool blocked);
    };
}
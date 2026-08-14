#pragma once

#include "BattleScene.h"
#include "Input.h"
#include "MainMenu.h"
#include <memory>

namespace radiance
{
    class GameApp final
    {
    public:
        int Run();

    private:
        void InitializeWindow();

        Input input_;
        MainMenu menu_;
        std::unique_ptr<BattleScene> battle_;
        bool running_ = true;
    };
}

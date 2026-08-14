#include "GameApp.h"
#include "CoreTypes.h"
#include "CrashDiagnostics.h"
#include <Windows.h>
#include <graphics.h>
#include <algorithm>
#include <chrono>
#include <thread>
namespace radiance
{
    void GameApp::InitializeWindow()
    {
        CrashDiagnostics::Install();
        initgraph(WindowWidth, WindowHeight);
        HWND window = GetHWnd();
        SetWindowTextW(window, L"空洞骑士 HOLLOW KNIGHT");
        const int x = (GetSystemMetrics(SM_CXSCREEN) - WindowWidth) / 2;
        const int y = (GetSystemMetrics(SM_CYSCREEN) - WindowHeight) / 2;
        MoveWindow(window, x, y, WindowWidth, WindowHeight, TRUE);
        setbkmode(TRANSPARENT);
        BeginBatchDraw();
    }

    int GameApp::Run()
    {
        InitializeWindow();
        using Clock = std::chrono::steady_clock;
        auto previous = Clock::now();
        while (running_ && IsWindow(GetHWnd()))
        {
            const auto now = Clock::now();
            float deltaTime = std::chrono::duration<float>(now - previous).count();
            previous = now;
            deltaTime = std::clamp(deltaTime, 0.0f, 1.0f / 30.0f);
            input_.Update();
            cleardevice();
            if (!battle_)
            {
                const MenuAction action = menu_.Update(deltaTime, input_);
                if (action == MenuAction::Start) battle_ = std::make_unique<BattleScene>();
                else if (action == MenuAction::Exit) running_ = false;
                menu_.Draw();
            }
            else if (input_.Pressed(VK_ESCAPE))
            {
                battle_.reset();
                menu_.Reset();
                menu_.Draw();
            }
            else
            {
                battle_->Update(deltaTime, input_);
                battle_->Draw();
            }
            FlushBatchDraw();
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        battle_.reset();
        EndBatchDraw();
        closegraph();
        return 0;
    }
}

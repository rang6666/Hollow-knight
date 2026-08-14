#include "MainMenu.h"
#include "CoreTypes.h"
#include <graphics.h>
#include <cmath>
namespace radiance
{
    MainMenu::MainMenu()
    {
        top_.Load(L"assets/stage/arena_top.png", 1280, 267);
        left_.Load(L"assets/stage/arena_left.png", 330, 710);
        right_.Load(L"assets/stage/arena_right.png", 500, 690);
        cloud_.Load(L"assets/stage/cloud.png", 256, 132);
        halo_.Load(L"assets/stage/radiant_halo.png", 319, 319);
    }
    void MainMenu::Reset() { selection_ = 0; controls_ = false; }
    MenuAction MainMenu::Update(float deltaTime, const Input& input)
    {
        elapsed_ += deltaTime;
        if (controls_)
        {
            if (input.Pressed(VK_ESCAPE) || input.Pressed(VK_RETURN)) controls_ = false;
            return MenuAction::None;
        }
        if (input.Pressed('W') || input.Pressed(VK_UP)) selection_ = (selection_ + 2) % 3;
        if (input.Pressed('S') || input.Pressed(VK_DOWN)) selection_ = (selection_ + 1) % 3;
        if (input.Pressed(VK_ESCAPE)) return MenuAction::Exit;
        if (!input.Pressed(VK_RETURN) && !input.Pressed(VK_SPACE)) return MenuAction::None;
        if (selection_ == 0) return MenuAction::Start;
        if (selection_ == 1) { controls_ = true; return MenuAction::None; }
        return MenuAction::Exit;
    }
    void MainMenu::Draw() const
    {
        setfillcolor(RGB(10, 11, 18)); solidrectangle(0, 0, WindowWidth, WindowHeight);
        if (top_.IsLoaded()) top_.DrawCentered(640.0f, 110.0f, 190);
        if (left_.IsLoaded()) left_.DrawCentered(115.0f, 380.0f, 145);
        if (right_.IsLoaded()) right_.DrawCentered(1160.0f, 380.0f, 145);
        for (int i = 0; i < 9; ++i)
        {
            const float x = std::fmod(i * 181.0f + elapsed_ * (9.0f + i), 1530.0f) - 125.0f;
            if (cloud_.IsLoaded()) cloud_.DrawCentered(x, 510.0f + (i % 3) * 64.0f,
                static_cast<unsigned char>(52 + i % 3 * 19), (i & 1) != 0);
        }
        if (halo_.IsLoaded()) halo_.DrawCentered(640.0f, 205.0f, 82);
        setbkmode(TRANSPARENT);
        settextcolor(RGB(247, 243, 226));
        settextstyle(62, 0, L"Georgia");
        outtextxy(395, 98, L"HOLLOW KNIGHT");
        settextstyle(34, 0, L"Microsoft YaHei UI Semibold");
        outtextxy(555, 176, L"空 洞 骑 士");
        setlinecolor(RGB(180, 177, 163));
        line(435, 224, 590, 224); line(690, 224, 845, 224);
        setfillcolor(RGB(217, 210, 181));
        solidrectangle(634, 218, 646, 230);
        if (controls_)
        {
            setfillcolor(RGB(15, 15, 24)); solidrectangle(310, 255, 970, 625);
            settextstyle(30, 0, L"Segoe UI Semibold"); settextcolor(RGB(246, 236, 202));
            outtextxy(550, 280, L"操作说明"); settextstyle(20, 0, L"Segoe UI"); settextcolor(RGB(215, 215, 220));
            outtextxy(410, 330, L"A / D：移动     Space / K：跳跃、二段跳");
            outtextxy(410, 370, L"Shift / L：黑冲     C：蓄力超冲");
            outtextxy(410, 410, L"J / Z：骨钉攻击、蓄力剑技");
            outtextxy(410, 450, L"方向键 + F / X：波、吼、下砸");
            outtextxy(410, 490, L"Q：聚集灵魂回血");
            outtextxy(410, 530, L"F1：切换无敌模式");
            settextcolor(RGB(158, 158, 170)); outtextxy(505, 575, L"Enter / Esc 返回"); return;
        }
        const wchar_t* choices[3] = { L"开始挑战", L"操作说明", L"退出游戏" };
        for (int i = 0; i < 3; ++i)
        {
            const int y = 315 + i * 65; const bool selected = i == selection_;
            if (selected && halo_.IsLoaded()) halo_.DrawCentered(640.0f, static_cast<float>(y + 18), 42);
            settextstyle(selected ? 30 : 25, 0, L"Segoe UI Semibold");
            settextcolor(selected ? RGB(255, 241, 190) : RGB(174, 174, 184)); outtextxy(575, y, choices[i]);
        }
        settextstyle(16, 0, L"Segoe UI"); settextcolor(RGB(130, 130, 143));
        outtextxy(507, 652, L"W/S 或方向键选择 · Enter 确认");
    }
}

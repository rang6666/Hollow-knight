#pragma once
#include "Assets.h"
#include "Input.h"
namespace radiance
{
    enum class MenuAction { None, Start, Exit };
    class MainMenu final
    {
    public:
        MainMenu();
        void Reset();
        MenuAction Update(float deltaTime, const Input& input);
        void Draw() const;
    private:
        Texture top_, left_, right_, cloud_, halo_;
        int selection_ = 0;
        bool controls_ = false;
        float elapsed_ = 0.0f;
    };
}

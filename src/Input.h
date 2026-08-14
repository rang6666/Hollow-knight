#pragma once

#include <array>
#include <Windows.h>

namespace radiance
{
    class Input final
    {
    public:
        void Update();

        bool Down(int virtualKey) const;
        bool Pressed(int virtualKey) const;
        bool Released(int virtualKey) const;

    private:
        static constexpr int KeyCount = 256;
        std::array<bool, KeyCount> current_{};
        std::array<bool, KeyCount> previous_{};
    };
}

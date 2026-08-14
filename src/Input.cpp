#include "Input.h"

namespace radiance
{
    void Input::Update()
    {
        previous_ = current_;
        for (int key = 0; key < KeyCount; ++key)
        {
            current_[key] = (GetAsyncKeyState(key) & 0x8000) != 0;
        }
    }

    bool Input::Down(int virtualKey) const
    {
        return virtualKey >= 0 && virtualKey < KeyCount && current_[virtualKey];
    }

    bool Input::Pressed(int virtualKey) const
    {
        return virtualKey >= 0 && virtualKey < KeyCount && current_[virtualKey] && !previous_[virtualKey];
    }

    bool Input::Released(int virtualKey) const
    {
        return virtualKey >= 0 && virtualKey < KeyCount && !current_[virtualKey] && previous_[virtualKey];
    }
}

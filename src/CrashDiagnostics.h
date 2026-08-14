#pragma once

namespace radiance
{
    class CrashDiagnostics final
    {
    public:
        static void Install();
        static void SetBattleContext(int phase, int attack);
    };
}

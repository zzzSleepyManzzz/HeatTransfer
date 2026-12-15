#pragma once

#include <imgui.h>

namespace HeatTransfer::Visualisation
{
    class Theme
    {
    public:
        Theme() = delete;

        static void ApplyCharcoal();
        static void PushPrimaryButton();
        static void PopPrimaryButton();

    private:
        static constexpr unsigned int ACCENT = 0x3B7DD8;
        static constexpr unsigned int LIGHT_ACCENT = 0x5A95E6;

        static ImVec4 FromHex(unsigned int rgb, float alpha = 1.0f);
    };
}

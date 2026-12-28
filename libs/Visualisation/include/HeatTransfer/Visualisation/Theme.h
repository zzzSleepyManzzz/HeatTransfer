#pragma once

#include <imgui.h>

namespace HeatTransfer::Visualisation
{
    class Theme
    {
    public:
        static constexpr float TOOLBAR_ITEM_WIDTH_EMS = 8.0f;
        static constexpr float TOOLBAR_GROUP_SPACING_EMS = 1.5f;

        Theme() = delete;

        static void ApplyCharcoal();
        static void PushPrimaryButton();
        static void PopPrimaryButton();
        static void LoadFonts();
        static void PushMonospaceFont();
        static void PopMonospaceFont();

    private:
        static constexpr int MONOSPACE_FONT = 1;

        static constexpr unsigned int ACCENT = 0x3B7DD8;
        static constexpr unsigned int LIGHT_ACCENT = 0x5A95E6;

        static ImVec4 FromHex(unsigned int rgb, float alpha = 1.0f);
    };
}

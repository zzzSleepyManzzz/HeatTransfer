#include "HeatTransfer/Visualisation/Theme.h"

namespace HeatTransfer::Visualisation
{
    void Theme::ApplyCharcoal()
    {
        ImGui::StyleColorsDark();

        ImGuiStyle& style = ImGui::GetStyle();
        style.FrameRounding = 3.0f;
        style.GrabRounding = 3.0f;
        style.TabRounding = 3.0f;
        style.ChildRounding = 3.0f;
        style.TabBarOverlineSize = 2.0f;

        const ImVec4 accent = FromHex(ACCENT);
        const ImVec4 lightAccent = FromHex(LIGHT_ACCENT);
        const ImVec4 transparent = FromHex(0x000000, 0.0f);

        ImVec4* colours = style.Colors;
        colours[ImGuiCol_Text] = FromHex(0xDFE1E5);
        colours[ImGuiCol_TextDisabled] = FromHex(0x7E838B);
        colours[ImGuiCol_WindowBg] = FromHex(0x1E1F22);
        colours[ImGuiCol_ChildBg] = transparent;
        colours[ImGuiCol_PopupBg] = FromHex(0x26282B);
        colours[ImGuiCol_Border] = FromHex(0x393B40);
        colours[ImGuiCol_BorderShadow] = transparent;
        colours[ImGuiCol_FrameBg] = FromHex(0x2B2D30);
        colours[ImGuiCol_FrameBgHovered] = FromHex(0x34363A);
        colours[ImGuiCol_FrameBgActive] = FromHex(0x3C3F44);
        colours[ImGuiCol_TitleBg] = FromHex(0x18191B);
        colours[ImGuiCol_TitleBgActive] = FromHex(0x18191B);
        colours[ImGuiCol_TitleBgCollapsed] = FromHex(0x18191B);
        colours[ImGuiCol_MenuBarBg] = FromHex(0x26282B);
        colours[ImGuiCol_ScrollbarBg] = transparent;
        colours[ImGuiCol_ScrollbarGrab] = FromHex(0x45484D);
        colours[ImGuiCol_ScrollbarGrabHovered] = FromHex(0x55585E);
        colours[ImGuiCol_ScrollbarGrabActive] = FromHex(0x63676E);
        colours[ImGuiCol_CheckMark] = FromHex(0xFFFFFF);
        colours[ImGuiCol_CheckboxSelectedBg] = accent;
        colours[ImGuiCol_SliderGrab] = accent;
        colours[ImGuiCol_SliderGrabActive] = lightAccent;
        colours[ImGuiCol_Button] = FromHex(0x34363A);
        colours[ImGuiCol_ButtonHovered] = FromHex(0x3F4247);
        colours[ImGuiCol_ButtonActive] = accent;
        colours[ImGuiCol_Header] = FromHex(0x2B2D30);
        colours[ImGuiCol_HeaderHovered] = FromHex(0x34363A);
        colours[ImGuiCol_HeaderActive] = FromHex(0x3C3F44);
        colours[ImGuiCol_Separator] = FromHex(0x393B40);
        colours[ImGuiCol_SeparatorHovered] = accent;
        colours[ImGuiCol_SeparatorActive] = accent;
        colours[ImGuiCol_ResizeGrip] = transparent;
        colours[ImGuiCol_ResizeGripHovered] = accent;
        colours[ImGuiCol_ResizeGripActive] = accent;
        colours[ImGuiCol_InputTextCursor] = FromHex(0xDFE1E5);
        colours[ImGuiCol_Tab] = FromHex(0x1E1F22);
        colours[ImGuiCol_TabHovered] = FromHex(0x34363A);
        colours[ImGuiCol_TabSelected] = FromHex(0x2B2D30);
        colours[ImGuiCol_TabSelectedOverline] = accent;
        colours[ImGuiCol_TabDimmed] = FromHex(0x1E1F22);
        colours[ImGuiCol_TabDimmedSelected] = FromHex(0x2B2D30);
        colours[ImGuiCol_TabDimmedSelectedOverline] = accent;
        colours[ImGuiCol_PlotLines] = accent;
        colours[ImGuiCol_PlotLinesHovered] = lightAccent;
        colours[ImGuiCol_PlotHistogram] = accent;
        colours[ImGuiCol_PlotHistogramHovered] = lightAccent;
        colours[ImGuiCol_TableHeaderBg] = FromHex(0x26282B);
        colours[ImGuiCol_TableBorderStrong] = FromHex(0x393B40);
        colours[ImGuiCol_TableBorderLight] = FromHex(0x2F3135);
        colours[ImGuiCol_TableRowBg] = transparent;
        colours[ImGuiCol_TableRowBgAlt] = FromHex(0xFFFFFF, 0.03f);
        colours[ImGuiCol_TextLink] = lightAccent;
        colours[ImGuiCol_TextSelectedBg] = FromHex(ACCENT, 0.35f);
        colours[ImGuiCol_TreeLines] = FromHex(0x393B40);
        colours[ImGuiCol_DragDropTarget] = accent;
        colours[ImGuiCol_NavCursor] = accent;
        colours[ImGuiCol_NavWindowingHighlight] = FromHex(0xFFFFFF, 0.7f);
        colours[ImGuiCol_NavWindowingDimBg] = FromHex(0x000000, 0.2f);
        colours[ImGuiCol_ModalWindowDimBg] = FromHex(0x000000, 0.5f);
    }

    ImVec4 Theme::FromHex(unsigned int rgb, float alpha)
    {
        const float red = (float)((rgb >> 16) & 0xFF) / 255.0f;
        const float green = (float)((rgb >> 8) & 0xFF) / 255.0f;
        const float blue = (float)(rgb & 0xFF) / 255.0f;

        return ImVec4(red, green, blue, alpha);
    }

    void Theme::PushPrimaryButton()
    {
        ImGui::PushStyleColor(ImGuiCol_Button, FromHex(ACCENT));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, FromHex(LIGHT_ACCENT));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, FromHex(ACCENT));
        ImGui::PushStyleColor(ImGuiCol_Text, FromHex(0xFFFFFF));
    }

    void Theme::PopPrimaryButton()
    {
        ImGui::PopStyleColor(4);
    }

    void Theme::LoadFonts()
    {
        ImGuiIO& io = ImGui::GetIO();
        io.Fonts->AddFontFromFileTTF(FONTS_DIR "/NotoSans-Regular.ttf");
        io.Fonts->AddFontFromFileTTF(FONTS_DIR "/NotoSansMono-Regular.ttf");
    }

    void Theme::PushMonospaceFont()
    {
        ImGui::PushFont(ImGui::GetIO().Fonts->Fonts[MONOSPACE_FONT], 0.0f);
    }

    void Theme::PopMonospaceFont()
    {
        ImGui::PopFont();
    }
}

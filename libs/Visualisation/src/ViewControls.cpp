#include "HeatTransfer/Visualisation/ViewControls.h"

#include <imgui.h>

#include "HeatTransfer/Visualisation/Theme.h"

namespace HeatTransfer::Visualisation
{
    void ViewControls::Create(bool& resetZoom, float& viewScale)
    {
        if (ImGui::Button("Reset view"))
        {
            resetZoom = true;
        }

        ImGui::SameLine(0.0f, ImGui::GetFontSize() * Theme::TOOLBAR_GROUP_SPACING_EMS);
        ImGui::TextUnformatted("View scale");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * Theme::TOOLBAR_ITEM_WIDTH_EMS);
        ImGui::SliderFloat("##View scale", &viewScale, 0.5f, 5.0f, "%.2f");
    }
}

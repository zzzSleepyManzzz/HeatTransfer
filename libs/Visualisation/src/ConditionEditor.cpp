#include "HeatTransfer/Visualisation/ConditionEditor.h"

#include <algorithm>
#include <format>
#include <stdexcept>

namespace HeatTransfer::Visualisation
{
    bool ConditionEditor::Edit(Core::FaceBoundaryCondition& condition)
    {
        const bool isTypeEdited = EditType(condition);
        const bool areValuesEdited = EditValues(condition);

        return isTypeEdited || areValuesEdited;
    }

    bool ConditionEditor::EditType(Core::FaceBoundaryCondition& condition)
    {
        int type = (int)condition.Type;
        const bool isEdited = ImGui::Combo("Type", &type, TYPE_OPTIONS, IM_ARRAYSIZE(TYPE_OPTIONS));

        condition.Type = (Core::BoundaryType)type;

        return isEdited;
    }

    bool ConditionEditor::EditValues(Core::FaceBoundaryCondition& condition)
    {
        bool isEdited = false;

        switch (condition.Type)
        {
            case Core::BoundaryType::FIXED_TEMPERATURE:
                isEdited |= EditPositive("Temperature [K]", condition.Temperature);
                break;

            case Core::BoundaryType::HEAT_FLUX:
                isEdited |= ImGui::InputDouble(
                    "Flux in [W/m²]", &condition.HeatFlux, 0.0, 0.0, NUMBER_FORMAT);
                break;

            case Core::BoundaryType::CONVECTION:
                isEdited |= EditPositive("h [W/(m² K)]", condition.HeatTransferCoefficient);
                isEdited |= EditPositive("Ambient [K]", condition.AmbientTemperature);
                break;
        }

        return isEdited;
    }

    bool ConditionEditor::EditPositive(const char* label, double& value)
    {
        const bool isEdited = ImGui::InputDouble(label, &value, 0.0, 0.0, NUMBER_FORMAT);

        value = std::max(0.0, value);

        return isEdited;
    }

    std::string ConditionEditor::Describe(const Core::FaceBoundaryCondition& condition)
    {
        switch (condition.Type)
        {
            case Core::BoundaryType::FIXED_TEMPERATURE:
                return std::format("{:.6g} K", condition.Temperature);

            case Core::BoundaryType::HEAT_FLUX:
                if (condition.HeatFlux == 0.0)
                    return "Insulated";

                return std::format("{:.6g} W/m²", condition.HeatFlux);

            case Core::BoundaryType::CONVECTION:
                return std::format("h = {:.6g}, {:.6g} K",
                                   condition.HeatTransferCoefficient,
                                   condition.AmbientTemperature);

            default:
                throw std::runtime_error("Invalid boundary type");
        }
    }

    ImVec4 ConditionEditor::GetColour(const Core::FaceBoundaryCondition& condition)
    {
        return TYPE_COLOURS[(int)condition.Type];
    }
}

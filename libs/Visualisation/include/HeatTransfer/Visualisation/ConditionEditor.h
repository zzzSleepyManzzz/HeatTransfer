#pragma once

#include <string>

#include <imgui.h>

#include "HeatTransfer/Core/FaceBoundaryCondition.h"

namespace HeatTransfer::Visualisation
{
    class ConditionEditor
    {
    public:
        ConditionEditor() = delete;

        static bool Edit(Core::FaceBoundaryCondition& condition);
        static bool EditPositive(const char* label, double& value);

        static std::string Describe(const Core::FaceBoundaryCondition& condition);
        static ImVec4 GetColour(const Core::FaceBoundaryCondition& condition);

    private:
        static constexpr const char* NUMBER_FORMAT = "%.10g";

        static constexpr const char* TYPE_OPTIONS[3] = {
            "Fixed temperature", "Heat flux", "Convection"};

        static constexpr ImVec4 TYPE_COLOURS[3] = {
            {0.39f, 0.73f, 0.35f, 1.0f}, {0.69f, 0.48f, 0.88f, 1.0f}, {0.24f, 0.72f, 0.77f, 1.0f}};

        static bool EditType(Core::FaceBoundaryCondition& condition);
        static bool EditValues(Core::FaceBoundaryCondition& condition);
    };
}

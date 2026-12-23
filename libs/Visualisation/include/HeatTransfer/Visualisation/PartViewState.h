#pragma once

#include <optional>
#include <set>

#include "HeatTransfer/Core/FaceBoundaryCondition.h"

namespace HeatTransfer::Visualisation
{
    struct PartViewState
    {
        bool ResetZoom;
        float ViewScale;
        int SplitAngleDegrees;

        std::set<int> SelectedSurfaceIds;
        std::optional<int> HoveredSurfaceId;

        int EditedSurfaceId;
        Core::FaceBoundaryCondition EditedCondition;
    };
}

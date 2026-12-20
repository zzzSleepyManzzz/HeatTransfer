#pragma once

#include <vector>

#include "HeatTransfer/Core/FaceBoundaryCondition.h"

namespace HeatTransfer::Core
{
    struct SurfaceBoundaryConditions
    {
        std::vector<int> SurfaceIds; // One per triangle
        std::vector<FaceBoundaryCondition> Surfaces;
    };
}

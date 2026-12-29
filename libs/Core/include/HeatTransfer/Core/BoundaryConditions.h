#pragma once

#include <vector>

#include "HeatTransfer/Core/SurfaceCondition.h"

namespace HeatTransfer::Core
{
    struct BoundaryConditions
    {
        std::vector<int> SurfaceIds;                     // One per triangle
        std::vector<SurfaceCondition> SurfaceConditions; // One per surface

        bool IsWellPosed() const;
    };
}

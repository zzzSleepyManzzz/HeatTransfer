#include "HeatTransfer/Core/BoundaryConditions.h"

namespace HeatTransfer::Core
{
    bool BoundaryConditions::IsWellPosed() const
    {
        // Must have at least one surface that is not a heat flux boundary

        for (const auto& surfaceCondition : SurfaceConditions)
        {
            if (surfaceCondition.Type != BoundaryType::HEAT_FLUX)
                return true;
        }

        return false;
    }
}

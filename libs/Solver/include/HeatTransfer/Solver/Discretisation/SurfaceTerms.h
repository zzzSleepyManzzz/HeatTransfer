#pragma once

#include "HeatTransfer/Core/Tensor3d.h"

namespace HeatTransfer::Solver
{
    struct SurfaceTerms
    {
        Core::Tensor3d Conductance; // Bi * area
        Core::Tensor3d HeatInput;   // (q * dx / k + Bi * T_ambient) * area
        Core::Tensor3d FixedTemperatureMask;
        Core::Tensor3d FixedTemperatures;
    };
}

#pragma once

#include "HeatTransfer/Core/Tensor3d.h"

namespace HeatTransfer::Solver
{
    struct SurfaceTerms
    {
        Core::Tensor3d Conductance;
        Core::Tensor3d HeatInput;
        Core::Tensor3d FixedTemperatureMask;
        Core::Tensor3d FixedTemperatures;
    };
}

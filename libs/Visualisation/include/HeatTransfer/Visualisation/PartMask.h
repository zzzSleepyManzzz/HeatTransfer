#pragma once

#include "HeatTransfer/Core/Tensor3d.h"

namespace HeatTransfer::Visualisation
{
    class PartMask
    {
    public:
        PartMask() = delete;

        static double Min(const Core::Tensor3d& field, const Core::Tensor3d& pointMask);
        static double Max(const Core::Tensor3d& field, const Core::Tensor3d& pointMask);
        static double Mean(const Core::Tensor3d& field, const Core::Tensor3d& pointMask);
    };
}

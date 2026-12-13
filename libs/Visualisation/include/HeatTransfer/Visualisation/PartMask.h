#pragma once

#include "HeatTransfer/Core/Tensor3d.h"

namespace HeatTransfer::Visualisation
{
    // Creates a point mask from a cell mask
    // Needed as it has the same dimensions as the temperature and residual tensors, so can be used
    // to compute statistics

    class PartMask
    {
    public:
        PartMask() = delete;

        static Core::Tensor3d BuildPointMask(const Core::Tensor3d& cellMask);

        static double Min(const Core::Tensor3d& field, const Core::Tensor3d& pointMask);
        static double Max(const Core::Tensor3d& field, const Core::Tensor3d& pointMask);
        static double Mean(const Core::Tensor3d& field, const Core::Tensor3d& pointMask);
    };
}

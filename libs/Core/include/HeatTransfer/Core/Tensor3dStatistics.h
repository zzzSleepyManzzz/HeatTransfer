#pragma once

#include "HeatTransfer/Core/Tensor3d.h"

namespace HeatTransfer::Core
{
    class Tensor3dStatistics
    {
    public:
        Tensor3dStatistics() = delete;

        static double Min(const Tensor3d& field, const Tensor3d& pointMask);
        static double Max(const Tensor3d& field, const Tensor3d& pointMask);
        static double Mean(const Tensor3d& field, const Tensor3d& pointMask);
    };
}

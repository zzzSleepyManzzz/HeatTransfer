#pragma once

#include <array>
#include <vector>

#include "HeatTransfer/Core/Tensor3d.h"

#include "HeatTransfer/Visualisation/SliceData.h"

namespace HeatTransfer::Visualisation
{
    class Slicer
    {
    public:
        Slicer() = delete;

        static SliceData Slice(const Core::Tensor3d& field,
                               const Core::Tensor3d& pointMask,
                               SliceAxis axis,
                               int index,
                               int targetNumPoints);

        static int ClampIndex(const Core::Tensor3d& field, SliceAxis axis, int index);
        static int AxisSize(const Core::Tensor3d& field, SliceAxis axis);

    private:
        static std::vector<Eigen::Index> SampleIndices(Eigen::Index size, Eigen::Index stride);
        static std::array<Eigen::Index, 3>
        MapToGridIndices(SliceAxis axis, Eigen::Index u, Eigen::Index v, Eigen::Index fixedIndex);
    };
}

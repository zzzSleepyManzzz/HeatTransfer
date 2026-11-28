#pragma once

#include <vector>

#include <Eigen/Dense>

#include "HeatTransfer/Core/Tensor3d.h"

namespace HeatTransfer::Core
{
    class Tensor3dSampler
    {
    public:
        Tensor3dSampler() = delete;

        static int ComputeStride(Eigen::Index numPoints, Eigen::Index targetNumPoints);

        static Tensor3d Downsample(const Tensor3d& tensor, int stride);
        static Tensor3d
        Upsample(const Tensor3d& sampled, int stride, const Tensor3d::Dimensions& dimensions);

    private:
        struct AxisInterpolation
        {
            Eigen::Index Lower;
            Eigen::Index Upper;
            double Weight;
        };

        static Eigen::Index SampledSize(Eigen::Index size, int stride);
        static Eigen::Index SamplePosition(Eigen::Index index, int stride, Eigen::Index size);
        static std::vector<AxisInterpolation> InterpolateAxis(Eigen::Index size, int stride);
    };
}

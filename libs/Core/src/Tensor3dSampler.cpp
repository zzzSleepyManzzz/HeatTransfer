#include "HeatTransfer/Core/Tensor3dSampler.h"

#include <algorithm>
#include <cmath>

namespace HeatTransfer::Core
{
    int Tensor3dSampler::ComputeStride(Eigen::Index numPoints, Eigen::Index targetNumPoints)
    {
        // Compute stride via cube root of ratio

        const double ratio = (double)numPoints / (double)std::max<Eigen::Index>(1, targetNumPoints);

        return std::max(1, (int)std::ceil(std::cbrt(ratio)));
    }

    Tensor3d Tensor3dSampler::Downsample(const Tensor3d& tensor, int stride)
    {
        // Keeps every stride-th point along each axis, plus the last point

        const Eigen::Index rows = tensor.dimension(0);
        const Eigen::Index cols = tensor.dimension(1);
        const Eigen::Index layers = tensor.dimension(2);

        Tensor3d sampled(
            SampledSize(rows, stride), SampledSize(cols, stride), SampledSize(layers, stride));

        for (Eigen::Index k = 0; k < sampled.dimension(2); k++)
        {
            for (Eigen::Index j = 0; j < sampled.dimension(1); j++)
            {
                for (Eigen::Index i = 0; i < sampled.dimension(0); i++)
                {
                    sampled(i, j, k) = tensor(SamplePosition(i, stride, rows),
                                              SamplePosition(j, stride, cols),
                                              SamplePosition(k, stride, layers));
                }
            }
        }

        return sampled;
    }

    Eigen::Index Tensor3dSampler::SampledSize(Eigen::Index size, int stride)
    {
        return (size + stride - 2) / stride + 1;
    }

    Eigen::Index Tensor3dSampler::SamplePosition(Eigen::Index index, int stride, Eigen::Index size)
    {
        return std::min(index * stride, size - 1);
    }

    Tensor3d Tensor3dSampler::Upsample(const Tensor3d& sampled,
                                       int stride,
                                       const Tensor3d::Dimensions& dimensions)
    {
        // Linearly interpolates between the sampled points, back onto the full grid

        const auto rows = InterpolateAxis(dimensions[0], stride);
        const auto cols = InterpolateAxis(dimensions[1], stride);
        const auto layers = InterpolateAxis(dimensions[2], stride);

        Tensor3d tensor(dimensions);

        for (Eigen::Index k = 0; k < dimensions[2]; k++)
        {
            for (Eigen::Index j = 0; j < dimensions[1]; j++)
            {
                for (Eigen::Index i = 0; i < dimensions[0]; i++)
                {
                    const auto& x = rows[i];
                    const auto& y = cols[j];
                    const auto& z = layers[k];

                    // Interpolate along the rows, then the columns, then the layers

                    const auto row = [&](Eigen::Index column, Eigen::Index layer)
                    {
                        return std::lerp(sampled(x.Lower, column, layer),
                                         sampled(x.Upper, column, layer),
                                         x.Weight);
                    };

                    const auto column = [&](Eigen::Index layer)
                    { return std::lerp(row(y.Lower, layer), row(y.Upper, layer), y.Weight); };

                    tensor(i, j, k) = std::lerp(column(z.Lower), column(z.Upper), z.Weight);
                }
            }
        }

        return tensor;
    }

    std::vector<Tensor3dSampler::AxisInterpolation>
    Tensor3dSampler::InterpolateAxis(Eigen::Index size, int stride)
    {
        // For each point along the full axis, the sampled points either side and the upper weight

        const Eigen::Index lastSample = SampledSize(size, stride) - 1;

        std::vector<AxisInterpolation> interpolations(size);

        for (Eigen::Index n = 0; n < size; n++)
        {
            const Eigen::Index lower = n / stride;
            const Eigen::Index upper = std::min(lower + 1, lastSample);

            const Eigen::Index lowerPosition = SamplePosition(lower, stride, size);
            const Eigen::Index upperPosition = SamplePosition(upper, stride, size);

            const double weight =
                upperPosition > lowerPosition
                    ? (double)(n - lowerPosition) / (double)(upperPosition - lowerPosition)
                    : 0.0;

            interpolations[n] = {lower, upper, weight};
        }

        return interpolations;
    }
}

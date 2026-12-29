#include <catch2/catch_all.hpp>

#include "HeatTransfer/Core/Tensor3dMapper.h"
#include "HeatTransfer/Core/Tensor3dSampler.h"

namespace HeatTransfer::Tests
{
    TEST_CASE("Tensor3d sampler should downsample and upsample")
    {
        using HeatTransfer::Core::Tensor3d;
        using HeatTransfer::Core::Tensor3dMapper;
        using HeatTransfer::Core::Tensor3dSampler;

        Tensor3d linear(10, 8, 6);

        for (Eigen::Index k = 0; k < 6; k++)
        {
            for (Eigen::Index j = 0; j < 8; j++)
            {
                for (Eigen::Index i = 0; i < 10; i++)
                {
                    linear(i, j, k) = 300.0 + 2.0 * (double)i - 3.0 * (double)j + 5.0 * (double)k;
                }
            }
        }

        auto maxDifference = [](const Tensor3d& a, const Tensor3d& b)
        {
            return (Tensor3dMapper::AsVector(a) - Tensor3dMapper::AsVector(b))
                .cwiseAbs()
                .maxCoeff();
        };

        SECTION("Downsampling keeps every stride-th point and the last point")
        {
            const auto sampled = Tensor3dSampler::Downsample(linear, 3);

            REQUIRE(sampled.dimension(0) == 4); // 0, 3, 6, 9
            REQUIRE(sampled.dimension(1) == 4); // 0, 3, 6, 7
            REQUIRE(sampled.dimension(2) == 3); // 0, 3, 5

            REQUIRE(sampled(1, 2, 1) == linear(3, 6, 3));
            REQUIRE(sampled(3, 3, 2) == linear(9, 7, 5));
        }

        SECTION("A stride of one gives back the same tensor")
        {
            const auto sampled = Tensor3dSampler::Downsample(linear, 1);
            const auto upsampled = Tensor3dSampler::Upsample(sampled, 1, linear.dimensions());

            REQUIRE(maxDifference(upsampled, linear) == 0.0);
        }

        SECTION("Upsampling reproduces a linear field")
        {
            const auto sampled = Tensor3dSampler::Downsample(linear, 3);
            const auto upsampled = Tensor3dSampler::Upsample(sampled, 3, linear.dimensions());

            REQUIRE(maxDifference(upsampled, linear) < 1e-12);
        }

        SECTION("The stride brings the tensor down to about the target number of points")
        {
            REQUIRE(Tensor3dSampler::ComputeStride(100 * 100 * 100, 125000) == 2);
            REQUIRE(Tensor3dSampler::ComputeStride(10 * 8 * 6, 125000) == 1);
        }
    }
}

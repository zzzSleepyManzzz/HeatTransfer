#pragma once

#include <array>

#include <Eigen/Dense>

namespace HeatTransfer::Core
{
    struct Triangle
    {
        std::array<Eigen::Vector3d, 3> Vertices;

        bool operator==(const Triangle&) const = default;
    };
}

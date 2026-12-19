#pragma once

#include <array>
#include <utility>
#include <vector>

#include "HeatTransfer/Core/Triangle.h"

namespace HeatTransfer::SimulationRunner
{
    class SurfaceSplitter
    {
    public:
        SurfaceSplitter() = delete;

        static std::vector<int> Split(const std::vector<Core::Triangle>& triangles,
                                      double splitAngleDegrees);

    private:
        using Point = std::array<double, 3>;
        using Edge = std::pair<Point, Point>;

        static constexpr int UNASSIGNED = -1;

        static std::vector<Eigen::Vector3d>
        BuildNormals(const std::vector<Core::Triangle>& triangles);

        static std::vector<std::vector<int>>
        BuildNeighbours(const std::vector<Core::Triangle>& triangles);

        static Edge BuildEdge(const Eigen::Vector3d& start, const Eigen::Vector3d& end);

        static double ComputeAngleDegrees(const Eigen::Vector3d& firstNormal,
                                          const Eigen::Vector3d& secondNormal);
    };
}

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
        using Point = std::array<double, 3>;
        using Edge = std::pair<Point, Point>;

        static constexpr int DEFAULT_SPLIT_ANGLE_DEGREES = 30;

        SurfaceSplitter() = delete;

        static std::vector<int> Split(const std::vector<Core::Triangle>& triangles,
                                      double splitAngleDegrees);

        static Edge BuildEdge(const Eigen::Vector3d& start, const Eigen::Vector3d& end);

        static std::vector<double> ComputeSurfaceAreas(const std::vector<Core::Triangle>& triangles,
                                                       const std::vector<int>& surfaceIds,
                                                       int numSurfaces);

    private:
        static constexpr int UNASSIGNED = -1;

        static std::vector<int>
        GroupTrianglesIntoSurfaces(const std::vector<Core::Triangle>& triangles,
                                   double splitAngleDegrees);

        static std::vector<Eigen::Vector3d>
        BuildNormals(const std::vector<Core::Triangle>& triangles);

        static std::vector<std::vector<int>>
        BuildNeighbours(const std::vector<Core::Triangle>& triangles);

        static void AssignSurfaceId(std::vector<int>& surfaceIds,
                                    int firstTriangle,
                                    int surfaceId,
                                    const std::vector<Eigen::Vector3d>& normals,
                                    const std::vector<std::vector<int>>& neighbours,
                                    double splitAngleDegrees);

        static double ComputeAngleDegrees(const Eigen::Vector3d& firstNormal,
                                          const Eigen::Vector3d& secondNormal);

        static std::vector<int> SortSurfacesByAreaDescending(const std::vector<double>& areas);

        static void RenumberSurfaceIds(const std::vector<int>& surfacesByAreaDescending,
                                       std::vector<int>& surfaceIds);
    };
}

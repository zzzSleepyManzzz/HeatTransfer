#include "HeatTransfer/SimulationRunner/SurfaceSplitter.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <numbers>

#include <tracy/Tracy.hpp>

namespace HeatTransfer::SimulationRunner
{
    std::vector<int> SurfaceSplitter::Split(const std::vector<Core::Triangle>& triangles,
                                            double splitAngleDegrees)
    {
        ZoneScoped;

        auto surfaceIds = GroupTrianglesIntoSurfaces(triangles, splitAngleDegrees);
        const int numSurfaces = std::ranges::max(surfaceIds) + 1;

        const auto areas = ComputeSurfaceAreas(triangles, surfaceIds, numSurfaces);
        const auto surfacesByAreaDescending = SortSurfacesByAreaDescending(areas);

        RenumberSurfaceIds(surfacesByAreaDescending, surfaceIds);

        return surfaceIds;
    }

    std::vector<int>
    SurfaceSplitter::GroupTrianglesIntoSurfaces(const std::vector<Core::Triangle>& triangles,
                                                double splitAngleDegrees)
    {
        // Group triangles that have angles below the split angle

        const auto normals = BuildNormals(triangles);
        const auto neighbours = BuildNeighbours(triangles);

        auto surfaceIds = std::vector<int>(triangles.size(), UNASSIGNED);
        int surfaceId = 0;

        for (int firstTriangle = 0; firstTriangle < (int)triangles.size(); firstTriangle++)
        {
            if (surfaceIds[firstTriangle] != UNASSIGNED)
                continue;

            AssignSurfaceId(
                surfaceIds, firstTriangle, surfaceId, normals, neighbours, splitAngleDegrees);

            surfaceId++;
        }

        return surfaceIds;
    }

    std::vector<Eigen::Vector3d>
    SurfaceSplitter::BuildNormals(const std::vector<Core::Triangle>& triangles)
    {
        std::vector<Eigen::Vector3d> normals;
        normals.reserve(triangles.size());

        for (const auto& triangle : triangles)
        {
            const auto& [a, b, c] = triangle.Vertices;

            normals.push_back((b - a).cross(c - a).normalized());
        }

        return normals;
    }

    std::vector<std::vector<int>>
    SurfaceSplitter::BuildNeighbours(const std::vector<Core::Triangle>& triangles)
    {
        ZoneScoped;

        auto neighbours = std::vector<std::vector<int>>(triangles.size());
        auto edgeToTriangles = std::map<Edge, std::vector<int>>();

        for (int t = 0; t < (int)triangles.size(); t++)
        {
            const auto& [a, b, c] = triangles[t].Vertices;

            for (const auto& edge : {BuildEdge(a, b), BuildEdge(b, c), BuildEdge(c, a)})
            {
                auto& trianglesOnEdge = edgeToTriangles[edge];

                for (const int neighbour : trianglesOnEdge)
                {
                    neighbours[t].push_back(neighbour);
                    neighbours[neighbour].push_back(t);
                }

                trianglesOnEdge.push_back(t);
            }
        }

        return neighbours;
    }

    SurfaceSplitter::Edge SurfaceSplitter::BuildEdge(const Eigen::Vector3d& start,
                                                     const Eigen::Vector3d& end)
    {
        const auto startPoint = Point{start.x(), start.y(), start.z()};
        const auto endPoint = Point{end.x(), end.y(), end.z()};

        return std::minmax(startPoint, endPoint);
    }

    void SurfaceSplitter::AssignSurfaceId(std::vector<int>& surfaceIds,
                                          int firstTriangle,
                                          int surfaceId,
                                          const std::vector<Eigen::Vector3d>& normals,
                                          const std::vector<std::vector<int>>& neighbours,
                                          double splitAngleDegrees)
    {
        auto trianglesToVisit = std::vector<int>{firstTriangle};

        while (!trianglesToVisit.empty())
        {
            const int currentTriangle = trianglesToVisit.back();
            trianglesToVisit.pop_back();

            surfaceIds[currentTriangle] = surfaceId;

            for (const int neighbour : neighbours[currentTriangle])
            {
                const double angleDegrees =
                    ComputeAngleDegrees(normals[currentTriangle], normals[neighbour]);

                if (surfaceIds[neighbour] == UNASSIGNED && angleDegrees <= splitAngleDegrees)
                    trianglesToVisit.push_back(neighbour);
            }
        }
    }

    double SurfaceSplitter::ComputeAngleDegrees(const Eigen::Vector3d& firstNormal,
                                                const Eigen::Vector3d& secondNormal)
    {
        const double cosine = std::clamp(firstNormal.dot(secondNormal), -1.0, 1.0);

        return std::acos(cosine) * 180.0 / std::numbers::pi;
    }

    std::vector<double>
    SurfaceSplitter::ComputeSurfaceAreas(const std::vector<Core::Triangle>& triangles,
                                         const std::vector<int>& surfaceIds,
                                         int numSurfaces)
    {
        std::vector<double> areas(numSurfaces, 0.0);

        for (std::size_t t = 0; t < triangles.size(); t++)
        {
            const auto& [a, b, c] = triangles[t].Vertices;

            areas[surfaceIds[t]] += 0.5 * (b - a).cross(c - a).norm();
        }

        return areas;
    }

    std::vector<int> SurfaceSplitter::SortSurfacesByAreaDescending(const std::vector<double>& areas)
    {
        std::vector<int> surfacesByAreaDescending;

        for (int surfaceId = 0; surfaceId < (int)areas.size(); surfaceId++)
        {
            surfacesByAreaDescending.push_back(surfaceId);
        }

        const auto isLarger = [&](int first, int second) { return areas[first] > areas[second]; };

        std::ranges::stable_sort(surfacesByAreaDescending, isLarger);

        return surfacesByAreaDescending;
    }

    void SurfaceSplitter::RenumberSurfaceIds(const std::vector<int>& surfacesByAreaDescending,
                                             std::vector<int>& surfaceIds)
    {
        std::vector<int> newSurfaceIds(surfacesByAreaDescending.size());

        for (int newSurfaceId = 0; newSurfaceId < (int)newSurfaceIds.size(); newSurfaceId++)
        {
            newSurfaceIds[surfacesByAreaDescending[newSurfaceId]] = newSurfaceId;
        }

        for (int& surfaceId : surfaceIds)
        {
            surfaceId = newSurfaceIds[surfaceId];
        }
    }
}

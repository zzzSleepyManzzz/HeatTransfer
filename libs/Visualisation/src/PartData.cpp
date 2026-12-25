#include "HeatTransfer/Visualisation/PartData.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <limits>
#include <map>

#include <tracy/Tracy.hpp>

#include "HeatTransfer/SimulationRunner/SurfaceSplitter.h"

namespace HeatTransfer::Visualisation
{
    PartData::PartData(const std::vector<Core::Triangle>& partGeometry, double splitAngleDegrees)
    {
        ZoneScoped;

        BuildPart(partGeometry, splitAngleDegrees);
        BuildOutlines();
    }

    void PartData::BuildPart(const std::vector<Core::Triangle>& partGeometry,
                             double splitAngleDegrees)
    {
        _triangles = partGeometry;
        _surfaceIds = SimulationRunner::SurfaceSplitter::Split(partGeometry, splitAngleDegrees);

        const int numSurfaces = std::ranges::max(_surfaceIds) + 1;

        const auto areas = SimulationRunner::SurfaceSplitter::ComputeSurfaceAreas(
            _triangles, _surfaceIds, numSurfaces);
        const auto areaVectors = ComputeSurfaceAreaVectors(numSurfaces);

        BuildSurfaces(areas, areaVectors);
    }

    std::vector<Eigen::Vector3d> PartData::ComputeSurfaceAreaVectors(int numSurfaces) const
    {
        std::vector<Eigen::Vector3d> areaVectors(numSurfaces, Eigen::Vector3d::Zero());

        for (std::size_t t = 0; t < _triangles.size(); t++)
        {
            areaVectors[_surfaceIds[t]] += ComputeAreaVector(_triangles[t]);
        }

        return areaVectors;
    }

    Eigen::Vector3d PartData::ComputeAreaVector(const Core::Triangle& triangle)
    {
        const auto& [a, b, c] = triangle.Vertices;

        return 0.5 * (b - a).cross(c - a);
    }

    void PartData::BuildSurfaces(const std::vector<double>& areas,
                                 const std::vector<Eigen::Vector3d>& areaVectors)
    {
        for (int surfaceId = 0; surfaceId < (int)areas.size(); surfaceId++)
        {
            const double area = areas[surfaceId];
            const auto direction = DescribeDirection(areaVectors[surfaceId], area);

            _surfaces.push_back({std::format("{} ({})", surfaceId + 1, direction), area});
        }
    }

    std::string PartData::DescribeDirection(const Eigen::Vector3d& areaVector, double area)
    {
        if (areaVector.norm() < ALIGNMENT_THRESHOLD * area)
            return "curved";

        const Eigen::Vector3d normal = areaVector.normalized();

        if (std::abs(normal.x()) > ALIGNMENT_THRESHOLD)
            return normal.x() > 0.0 ? "right" : "left";
        if (std::abs(normal.y()) > ALIGNMENT_THRESHOLD)
            return normal.y() > 0.0 ? "back" : "front";
        if (std::abs(normal.z()) > ALIGNMENT_THRESHOLD)
            return normal.z() > 0.0 ? "top" : "bottom";

        return "angled";
    }

    void PartData::BuildOutlines()
    {
        // Find the edges that are shared by two triangles with different surface IDs

        ZoneScoped;

        for (const auto& [edge, triangles] : FindTrianglesOnEdges())
        {
            if (triangles.size() == 2 && _surfaceIds[triangles[0]] != _surfaceIds[triangles[1]])
            {
                AddOutline(edge, triangles[0], triangles[1]);
            }
        }
    }

    std::map<PartData::Edge, std::vector<int>> PartData::FindTrianglesOnEdges() const
    {
        auto edgeToTriangles = std::map<Edge, std::vector<int>>();

        for (int t = 0; t < (int)_triangles.size(); t++)
        {
            const auto& [a, b, c] = _triangles[t].Vertices;

            edgeToTriangles[SimulationRunner::SurfaceSplitter::BuildEdge(a, b)].push_back(t);
            edgeToTriangles[SimulationRunner::SurfaceSplitter::BuildEdge(b, c)].push_back(t);
            edgeToTriangles[SimulationRunner::SurfaceSplitter::BuildEdge(c, a)].push_back(t);
        }

        return edgeToTriangles;
    }

    void PartData::AddOutline(const Edge& edge, int firstTriangle, int secondTriangle)
    {
        const auto& [start, end] = edge;

        _outlines.push_back({Eigen::Vector3d(start[0], start[1], start[2]),
                             Eigen::Vector3d(end[0], end[1], end[2]),
                             ComputeAreaVector(_triangles[firstTriangle]),
                             ComputeAreaVector(_triangles[secondTriangle])});
    }

    std::optional<int> PartData::FindClosestSurface(const Eigen::Vector3d& rayOrigin,
                                                    const Eigen::Vector3d& rayDirection) const
    {
        ZoneScoped;

        std::optional<int> closestSurface;
        double shortestDistance = std::numeric_limits<double>::max();

        for (std::size_t t = 0; t < _triangles.size(); t++)
        {
            const auto distance = ComputeHitDistance(_triangles[t], rayOrigin, rayDirection);

            if (distance.has_value() && distance.value() < shortestDistance)
            {
                closestSurface = _surfaceIds[t];
                shortestDistance = distance.value();
            }
        }

        return closestSurface;
    }

    std::optional<double> PartData::ComputeHitDistance(const Core::Triangle& triangle,
                                                       const Eigen::Vector3d& rayOrigin,
                                                       const Eigen::Vector3d& rayDirection)
    {
        const auto& [a, b, c] = triangle.Vertices;

        Eigen::Matrix3d directions;
        directions << b - a, c - a, -rayDirection;

        if (directions.determinant() == 0.0)
            return std::nullopt;

        const Eigen::Vector3d hit = directions.inverse() * (rayOrigin - a);
        const double alongAB = hit.x();
        const double alongAC = hit.y();
        const double distance = hit.z();

        if (alongAB < 0.0 || alongAC < 0.0 || alongAB + alongAC > 1.0)
            return std::nullopt;

        return distance;
    }

    const std::vector<Core::Triangle>& PartData::GetTriangles() const
    {
        return _triangles;
    }

    const std::vector<int>& PartData::GetSurfaceIds() const
    {
        return _surfaceIds;
    }

    const std::vector<PartSurface>& PartData::GetSurfaces() const
    {
        return _surfaces;
    }

    const std::vector<PartOutline>& PartData::GetOutlines() const
    {
        return _outlines;
    }
}

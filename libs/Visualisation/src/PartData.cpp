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
    PartData::PartData(const SimulationRunner::SimulationConfig& config, double splitAngleDegrees)
    {
        ZoneScoped;

        if (config.PartGeometry.has_value())
        {
            BuildPart(config.PartGeometry.value(), splitAngleDegrees);
        }
        else
        {
            BuildBox(config.Parameters);
        }

        BuildOutlines();
    }

    void PartData::BuildBox(const Core::SimulationParameters& parameters)
    {
        const double h = parameters.GridSpacing;

        const Eigen::Vector3d corner(0.0, 0.0, 0.0);
        const Eigen::Vector3d length((parameters.Columns - 1) * h, 0.0, 0.0);
        const Eigen::Vector3d width(0.0, (parameters.Rows - 1) * h, 0.0);
        const Eigen::Vector3d height(0.0, 0.0, (parameters.Layers - 1) * h);

        AddBoxFace("Left", corner, height, width);
        AddBoxFace("Right", length, width, height);
        AddBoxFace("Top", height, length, width);
        AddBoxFace("Bottom", corner, width, length);
        AddBoxFace("Front", corner, length, height);
        AddBoxFace("Back", width, height, length);
    }

    void PartData::AddBoxFace(const char* name,
                              const Eigen::Vector3d& start,
                              const Eigen::Vector3d& firstSide,
                              const Eigen::Vector3d& secondSide)
    {
        const Eigen::Vector3d end = start + firstSide + secondSide;

        _triangles.push_back({{start, start + firstSide, end}});
        _triangles.push_back({{start, end, start + secondSide}});
        _surfaceIds.insert(_surfaceIds.end(), 2, (int)_surfaces.size());
        _surfaces.push_back({name, firstSide.cross(secondSide).norm()});
    }

    void PartData::BuildPart(const std::vector<Core::Triangle>& partGeometry,
                             double splitAngleDegrees)
    {
        _triangles = partGeometry;
        _surfaceIds = SimulationRunner::SurfaceSplitter::Split(partGeometry, splitAngleDegrees);

        const int numSurfaces = std::ranges::max(_surfaceIds) + 1;

        const auto areas = ComputeSurfaceAreas(numSurfaces);
        const auto areaVectors = ComputeSurfaceAreaVectors(numSurfaces);

        const auto surfacesByAreaDescending = SortSurfacesByAreaDescending(areas);

        BuildSurfaces(surfacesByAreaDescending, areas, areaVectors);
        RenumberSurfaceIds(surfacesByAreaDescending);
    }

    std::vector<double> PartData::ComputeSurfaceAreas(int numSurfaces) const
    {
        std::vector<double> areas(numSurfaces, 0.0);

        for (std::size_t t = 0; t < _triangles.size(); t++)
        {
            areas[_surfaceIds[t]] += ComputeAreaVector(_triangles[t]).norm();
        }

        return areas;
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

    std::vector<int> PartData::SortSurfacesByAreaDescending(const std::vector<double>& areas)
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

    void PartData::BuildSurfaces(const std::vector<int>& surfacesByAreaDescending,
                                 const std::vector<double>& areas,
                                 const std::vector<Eigen::Vector3d>& areaVectors)
    {
        for (int rank = 0; rank < (int)surfacesByAreaDescending.size(); rank++)
        {
            const int surfaceId = surfacesByAreaDescending[rank];
            const double area = areas[surfaceId];
            const auto direction = DescribeDirection(areaVectors[surfaceId], area);

            _surfaces.push_back({std::format("{} ({})", rank + 1, direction), area});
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

    void PartData::RenumberSurfaceIds(const std::vector<int>& surfacesByAreaDescending)
    {
        std::vector<int> newSurfaceIds(surfacesByAreaDescending.size());

        for (int newSurfaceId = 0; newSurfaceId < (int)newSurfaceIds.size(); newSurfaceId++)
        {
            newSurfaceIds[surfacesByAreaDescending[newSurfaceId]] = newSurfaceId;
        }

        for (int& surfaceId : _surfaceIds)
        {
            surfaceId = newSurfaceIds[surfaceId];
        }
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

#include "HeatTransfer/Visualisation/VolumeMesh.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

#include <implot.h>

#include <tracy/Tracy.hpp>

namespace HeatTransfer::Visualisation
{
    void
    VolumeMesh::AddSlice(const SliceData& slice, double valueMin, double valueMax, int colormap)
    {
        AddGrid(slice, slice.Xs, slice.Ys, slice.Zs, valueMin, valueMax, colormap);
    }

    void
    VolumeMesh::AddSurface(const SliceData& slice, double valueMin, double valueMax, int colormap)
    {
        AddGrid(slice, slice.U, slice.V, slice.Values, valueMin, valueMax, colormap);
    }

    void VolumeMesh::AddGrid(const SliceData& slice,
                             const std::vector<double>& xs,
                             const std::vector<double>& ys,
                             const std::vector<double>& zs,
                             double valueMin,
                             double valueMax,
                             int colormap)
    {
        // Triangulates the slice (two triangles per grid cell) and colours each vertex by mapping
        // its value from [valueMin, valueMax] onto the colormap. Degenerate slices are skipped

        ZoneScoped;

        if (!slice.IsPlane())
            return;

        const auto base = (unsigned int)_xs.size();

        _xs.insert(_xs.end(), xs.begin(), xs.end());
        _ys.insert(_ys.end(), ys.begin(), ys.end());
        _zs.insert(_zs.end(), zs.begin(), zs.end());

        // Colour of every vertex in this slice
        const double range = valueMax > valueMin ? valueMax - valueMin : 1.0;

        std::vector<ImU32> vertexColours;
        vertexColours.reserve(slice.Values.size());

        for (const auto value : slice.Values)
        {
            const auto normalisedValue = (float)std::clamp((value - valueMin) / range, 0.0, 1.0);
            vertexColours.push_back(
                ImGui::ColorConvertFloat4ToU32(ImPlot::SampleColormap(normalisedValue, colormap)));
        }

        // Two triangles per grid cell
        auto addCorner = [&](int u, int v)
        {
            const auto local = (unsigned int)(v * slice.UCount + u);
            _indices.push_back(base + local);
            _colours.push_back(vertexColours[local]);
        };

        auto isInPart = [&](int u, int v) { return slice.IsInPart[v * slice.UCount + u]; };

        for (int v = 0; v < slice.VCount - 1; v++)
        {
            for (int u = 0; u < slice.UCount - 1; u++)
            {
                if (isInPart(u, v) && isInPart(u + 1, v) && isInPart(u + 1, v + 1))
                {
                    addCorner(u, v);
                    addCorner(u + 1, v);
                    addCorner(u + 1, v + 1);
                }

                if (isInPart(u, v) && isInPart(u + 1, v + 1) && isInPart(u, v + 1))
                {
                    addCorner(u, v);
                    addCorner(u + 1, v + 1);
                    addCorner(u, v + 1);
                }

                if (isInPart(u, v) && isInPart(u + 1, v) && isInPart(u, v + 1) &&
                    !isInPart(u + 1, v + 1))
                {
                    addCorner(u, v);
                    addCorner(u + 1, v);
                    addCorner(u, v + 1);
                }

                if (isInPart(u + 1, v) && isInPart(u + 1, v + 1) && isInPart(u, v + 1) &&
                    !isInPart(u, v))
                {
                    addCorner(u + 1, v);
                    addCorner(u + 1, v + 1);
                    addCorner(u, v + 1);
                }
            }
        }
    }

    void VolumeMesh::AddPart(const std::vector<Core::Triangle>& partGeometry,
                             double gridSpacing,
                             const Core::Tensor3d& field,
                             const Core::Tensor3d& pointMask,
                             double valueMin,
                             double valueMax,
                             int colormap)
    {
        ZoneScoped;

        const Eigen::Vector3d gridMax((double)field.dimension(1) - 1,
                                      (double)field.dimension(0) - 1,
                                      (double)field.dimension(2) - 1);

        const double range = valueMax > valueMin ? valueMax - valueMin : 1.0;

        auto getColour = [&](std::size_t, const Eigen::Vector3d& point)
        {
            const double value = SampleField(field, pointMask, point);
            const auto normalisedValue = (float)std::clamp((value - valueMin) / range, 0.0, 1.0);

            return ImGui::ColorConvertFloat4ToU32(
                ImPlot::SampleColormap(normalisedValue, colormap));
        };

        AddTriangles(partGeometry, gridSpacing, gridMax, getColour);
    }

    void VolumeMesh::AddPartSurfaces(const std::vector<Core::Triangle>& partGeometry,
                                     const Core::SimulationParameters& parameters,
                                     const std::vector<ImU32>& triangleColours)
    {
        ZoneScoped;

        const Eigen::Vector3d gridMax(
            parameters.Columns - 1, parameters.Rows - 1, parameters.Layers - 1);

        auto getColour = [&](std::size_t triangle, const Eigen::Vector3d&)
        { return triangleColours[triangle]; };

        AddTriangles(partGeometry, parameters.GridSpacing, gridMax, getColour);
    }

    void VolumeMesh::AddTriangles(
        const std::vector<Core::Triangle>& partGeometry,
        double gridSpacing,
        const Eigen::Vector3d& gridMax,
        const std::function<ImU32(std::size_t triangle, const Eigen::Vector3d& point)>& getColour)
    {
        const bool isInsideOut = ComputeSignedVolume(partGeometry) < 0.0;
        const double maxEdge = ComputeMaxEdge(partGeometry, gridSpacing);

        for (std::size_t t = 0; t < partGeometry.size(); t++)
        {
            const auto& triangle = partGeometry[t];

            auto addCorner = [&](const Eigen::Vector3d& point)
            {
                _indices.push_back((unsigned int)_xs.size());
                _xs.push_back(point.x());
                _ys.push_back(point.y());
                _zs.push_back(point.z());
                _colours.push_back(getColour(t, point));
            };

            const Eigen::Vector3d a = (triangle.Vertices[0] / gridSpacing).cwiseMin(gridMax);
            Eigen::Vector3d b = (triangle.Vertices[1] / gridSpacing).cwiseMin(gridMax);
            Eigen::Vector3d c = (triangle.Vertices[2] / gridSpacing).cwiseMin(gridMax);

            if (isInsideOut)
            {
                std::swap(b, c);
            }

            const int segments = CountSegments(a, b, c, maxEdge);
            const Eigen::Vector3d stepAB = (b - a) / segments;
            const Eigen::Vector3d stepAC = (c - a) / segments;

            auto point = [&](int alongAB, int alongAC) -> Eigen::Vector3d
            { return a + (double)alongAB * stepAB + (double)alongAC * stepAC; };

            for (int alongAB = 0; alongAB < segments; alongAB++)
            {
                for (int alongAC = 0; alongAC < segments - alongAB; alongAC++)
                {
                    addCorner(point(alongAB, alongAC));
                    addCorner(point(alongAB + 1, alongAC));
                    addCorner(point(alongAB, alongAC + 1));

                    if (alongAC < segments - alongAB - 1)
                    {
                        addCorner(point(alongAB + 1, alongAC));
                        addCorner(point(alongAB + 1, alongAC + 1));
                        addCorner(point(alongAB, alongAC + 1));
                    }
                }
            }
        }
    }

    double VolumeMesh::ComputeSignedVolume(const std::vector<Core::Triangle>& partGeometry)
    {
        double volume = 0.0;

        for (const auto& triangle : partGeometry)
        {
            const auto& [a, b, c] = triangle.Vertices;
            volume += a.dot(b.cross(c)) / 6.0;
        }

        return volume;
    }

    double VolumeMesh::ComputeMaxEdge(const std::vector<Core::Triangle>& partGeometry,
                                      double gridSpacing)
    {
        double triangleCount = 0.0;

        for (const auto& triangle : partGeometry)
        {
            const int segments = CountSegments(triangle.Vertices[0],
                                               triangle.Vertices[1],
                                               triangle.Vertices[2],
                                               MAX_EDGE * gridSpacing);
            triangleCount += (double)segments * segments;
        }

        return MAX_EDGE * std::max(1.0, std::sqrt(triangleCount / TARGET_TRIANGLES));
    }

    int VolumeMesh::CountSegments(const Eigen::Vector3d& a,
                                  const Eigen::Vector3d& b,
                                  const Eigen::Vector3d& c,
                                  double maxEdge)
    {
        const double longestEdge = std::max({(b - a).norm(), (c - b).norm(), (a - c).norm()});

        return std::max(1, (int)std::ceil(longestEdge / maxEdge));
    }

    double VolumeMesh::SampleField(const Core::Tensor3d& field,
                                   const Core::Tensor3d& pointMask,
                                   const Eigen::Vector3d& point)
    {
        const auto i = std::clamp((Eigen::Index)point.y(), (Eigen::Index)0, field.dimension(0) - 2);
        const auto j = std::clamp((Eigen::Index)point.x(), (Eigen::Index)0, field.dimension(1) - 2);
        const auto k = std::clamp((Eigen::Index)point.z(), (Eigen::Index)0, field.dimension(2) - 2);

        const double rowFraction = point.y() - (double)i;
        const double columnFraction = point.x() - (double)j;
        const double layerFraction = point.z() - (double)k;

        const std::array<double, 2> rowWeights = {1.0 - rowFraction, rowFraction};
        const std::array<double, 2> columnWeights = {1.0 - columnFraction, columnFraction};
        const std::array<double, 2> layerWeights = {1.0 - layerFraction, layerFraction};

        double partSum = 0.0;
        double partWeight = 0.0;

        for (int rowOffset = 0; rowOffset <= 1; rowOffset++)
        {
            for (int columnOffset = 0; columnOffset <= 1; columnOffset++)
            {
                for (int layerOffset = 0; layerOffset <= 1; layerOffset++)
                {
                    const Eigen::Index row = i + rowOffset;
                    const Eigen::Index column = j + columnOffset;
                    const Eigen::Index layer = k + layerOffset;

                    const double weight = rowWeights[rowOffset] * columnWeights[columnOffset] *
                                          layerWeights[layerOffset] * pointMask(row, column, layer);

                    partSum += weight * field(row, column, layer);
                    partWeight += weight;
                }
            }
        }

        if (partWeight == 0.0)
            return field(i, j, k);

        return partSum / partWeight;
    }

    VolumeMesh VolumeMesh::BuildFrontFaces(const ImPlot3DQuat& rotation) const
    {
        ZoneScoped;

        VolumeMesh frontFaces;

        auto position = [&](std::size_t corner)
        {
            const auto vertex = _indices[corner];
            return ImPlot3DPoint(_xs[vertex], _ys[vertex], _zs[vertex]);
        };

        auto addCorner = [&](std::size_t corner, float shade)
        {
            const auto point = position(corner);
            auto colour = ImGui::ColorConvertU32ToFloat4(_colours[corner]);

            colour.x *= shade;
            colour.y *= shade;
            colour.z *= shade;

            frontFaces._indices.push_back((unsigned int)frontFaces._xs.size());
            frontFaces._xs.push_back(point.x);
            frontFaces._ys.push_back(point.y);
            frontFaces._zs.push_back(point.z);
            frontFaces._colours.push_back(ImGui::ColorConvertFloat4ToU32(colour));
        };

        for (std::size_t firstCorner = 0; firstCorner < _indices.size(); firstCorner += 3)
        {
            const auto a = position(firstCorner);
            const auto b = position(firstCorner + 1);
            const auto c = position(firstCorner + 2);

            const auto normal = rotation * (b - a).Cross(c - a);

            if (normal.z <= 0.0)
            {
                continue;
            }

            const auto shade = (float)(0.5 + 0.5 * normal.Normalized().z);

            addCorner(firstCorner, shade);
            addCorner(firstCorner + 1, shade);
            addCorner(firstCorner + 2, shade);
        }

        return frontFaces;
    }

    void VolumeMesh::Clear()
    {
        _xs.clear();
        _ys.clear();
        _zs.clear();
        _indices.clear();
        _colours.clear();
    }

    bool VolumeMesh::IsEmpty() const
    {
        return _indices.empty();
    }

    const std::vector<double>& VolumeMesh::GetXs() const
    {
        return _xs;
    }

    const std::vector<double>& VolumeMesh::GetYs() const
    {
        return _ys;
    }

    const std::vector<double>& VolumeMesh::GetZs() const
    {
        return _zs;
    }

    const std::vector<unsigned int>& VolumeMesh::GetIndices() const
    {
        return _indices;
    }

    std::vector<ImU32>& VolumeMesh::GetColours()
    {
        return _colours;
    }
}

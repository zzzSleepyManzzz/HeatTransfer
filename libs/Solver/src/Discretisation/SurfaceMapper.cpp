#include "HeatTransfer/Solver/Discretisation/SurfaceMapper.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include <tracy/Tracy.hpp>

#include "HeatTransfer/Solver/Discretisation/Stencil.h"

namespace HeatTransfer::Solver
{
    SurfaceTerms SurfaceMapper::Map(const std::vector<Core::Triangle>& triangles,
                                    const Core::BoundaryConditions& boundaryConditions,
                                    const Core::Tensor3d& solidMask,
                                    const Core::SimulationParameters& parameters,
                                    const Core::MaterialProperties& materialProperties)
    {
        // Map the surface boundary conditions onto the grid points

        // 1. Cut the triangles into smaller pieces
        // 2. Find the grid points around the centre of each piece
        // 3. For each piece, add the contribution to the closest grid points

        ZoneScoped;

        if (boundaryConditions.SurfaceIds.size() != triangles.size())
            throw std::invalid_argument("Each triangle needs a surface ID");

        const double dx = parameters.GridSpacing;
        const double k_coeff = materialProperties.ThermalConductivity;

        auto surfaceTerms = BuildEmptySurfaceTerms(parameters);

        for (std::size_t t = 0; t < triangles.size(); t++)
        {
            std::size_t surfaceId = boundaryConditions.SurfaceIds[t];
            const auto& surfaceCondition = boundaryConditions.SurfaceConditions.at(surfaceId);

            const auto scaledTriangle = ScaleToGrid(triangles[t], dx);

            for (const auto& piece : CutIntoPieces(scaledTriangle))
            {
                const auto points = FindNearbyPoints(solidMask, piece.Centre);

                if (points.empty())
                    continue;

                AddContribution(surfaceTerms, surfaceCondition, piece, points, dx, k_coeff);
            }
        }

        return surfaceTerms;
    }

    SurfaceTerms SurfaceMapper::BuildEmptySurfaceTerms(const Core::SimulationParameters& parameters)
    {
        auto zeros = Core::Tensor3d(parameters.Rows, parameters.Columns, parameters.Layers);
        zeros.setZero();

        return SurfaceTerms{.Conductance = zeros,
                            .HeatInput = zeros,
                            .FixedTemperatureMask = zeros,
                            .FixedTemperatures = zeros};
    }

    Core::Triangle SurfaceMapper::ScaleToGrid(const Core::Triangle& triangle, double gridSpacing)
    {
        auto scaledTriangle = triangle;

        for (auto& vertex : scaledTriangle.Vertices)
        {
            vertex /= gridSpacing;
        }

        return scaledTriangle;
    }

    std::vector<SurfaceMapper::Piece> SurfaceMapper::CutIntoPieces(const Core::Triangle& triangle)
    {
        // Cut a triangle into 4 pieces and repeat until all pieces are smaller than MAX_PIECE_EDGE

        std::vector<Piece> pieces;
        std::vector<Core::Triangle> trianglesToCut = {triangle};

        while (!trianglesToCut.empty())
        {
            const auto [a, b, c] = trianglesToCut.back().Vertices;
            trianglesToCut.pop_back();

            const double longestEdge = std::max({(b - a).norm(), (c - b).norm(), (a - c).norm()});

            if (longestEdge <= MAX_PIECE_EDGE)
            {
                const Eigen::Vector3d centre = (a + b + c) / 3.0;
                const double area = 0.5 * (b - a).cross(c - a).norm();

                pieces.push_back({centre, area});
                continue;
            }

            const Eigen::Vector3d middleAB = (a + b) / 2.0;
            const Eigen::Vector3d middleBC = (b + c) / 2.0;
            const Eigen::Vector3d middleCA = (c + a) / 2.0;

            trianglesToCut.push_back({{a, middleAB, middleCA}});
            trianglesToCut.push_back({{b, middleBC, middleAB}});
            trianglesToCut.push_back({{c, middleCA, middleBC}});
            trianglesToCut.push_back({{middleAB, middleBC, middleCA}});
        }

        return pieces;
    }

    std::vector<SurfaceMapper::NearbyPoint>
    SurfaceMapper::FindNearbyPoints(const Core::Tensor3d& solidMask,
                                    const Eigen::Vector3d& position)
    {
        const auto firstI = (Eigen::Index)std::floor(position.y());
        const auto firstJ = (Eigen::Index)std::floor(position.x());
        const auto firstK = (Eigen::Index)std::floor(position.z());

        std::vector<NearbyPoint> points;

        for (Eigen::Index k = firstK; k <= firstK + 1; k++)
        {
            for (Eigen::Index j = firstJ; j <= firstJ + 1; j++)
            {
                for (Eigen::Index i = firstI; i <= firstI + 1; i++)
                {
                    if (Stencil::ControlVolume(solidMask, i, j, k) == 0.0)
                        continue;

                    const double closenessX = 1.0 - std::abs(position.x() - (double)j);
                    const double closenessY = 1.0 - std::abs(position.y() - (double)i);
                    const double closenessZ = 1.0 - std::abs(position.z() - (double)k);
                    const double closeness = closenessX * closenessY * closenessZ;

                    if (closeness > 0.0)
                        points.push_back({i, j, k, closeness});
                }
            }
        }

        return points;
    }

    void SurfaceMapper::AddContribution(SurfaceTerms& surfaceTerms,
                                        const Core::SurfaceCondition& surfaceCondition,
                                        const Piece& piece,
                                        const std::vector<NearbyPoint>& points,
                                        double gridSpacing,
                                        double thermalConductivity)
    {
        if (surfaceCondition.Type == Core::BoundaryType::FIXED_TEMPERATURE)
        {
            FixClosestPoint(surfaceTerms, points, surfaceCondition.Temperature);
        }

        if (surfaceCondition.Type == Core::BoundaryType::HEAT_FLUX)
        {
            const double heatFluxTerm =
                piece.Area * surfaceCondition.HeatFlux * gridSpacing / thermalConductivity;

            ShareBetweenPoints(surfaceTerms.HeatInput, points, heatFluxTerm);
        }

        if (surfaceCondition.Type == Core::BoundaryType::CONVECTION)
        {
            const double biotNumber =
                surfaceCondition.HeatTransferCoefficient * gridSpacing / thermalConductivity;
            const double conductance = piece.Area * biotNumber;
            const double convectionTerm = conductance * surfaceCondition.AmbientTemperature;

            ShareBetweenPoints(surfaceTerms.Conductance, points, conductance);
            ShareBetweenPoints(surfaceTerms.HeatInput, points, convectionTerm);
        }
    }

    void SurfaceMapper::FixClosestPoint(SurfaceTerms& surfaceTerms,
                                        const std::vector<NearbyPoint>& points,
                                        double temperature)
    {
        const auto isFurther = [](const NearbyPoint& first, const NearbyPoint& second)
        { return first.Closeness < second.Closeness; };

        const auto& closest = *std::max_element(points.begin(), points.end(), isFurther);

        surfaceTerms.FixedTemperatureMask(closest.I, closest.J, closest.K) = 1.0;
        surfaceTerms.FixedTemperatures(closest.I, closest.J, closest.K) = temperature;
    }

    void SurfaceMapper::ShareBetweenPoints(Core::Tensor3d& tensor,
                                           const std::vector<NearbyPoint>& points,
                                           double value)
    {
        double totalCloseness = 0.0;

        for (const auto& point : points)
        {
            totalCloseness += point.Closeness;
        }

        for (const auto& point : points)
        {
            tensor(point.I, point.J, point.K) += value * point.Closeness / totalCloseness;
        }
    }
}

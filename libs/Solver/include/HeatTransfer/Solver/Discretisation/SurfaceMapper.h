#pragma once

#include <vector>

#include "HeatTransfer/Core/BoundaryConditions.h"
#include "HeatTransfer/Core/MaterialProperties.h"
#include "HeatTransfer/Core/SimulationParameters.h"
#include "HeatTransfer/Core/Tensor3d.h"
#include "HeatTransfer/Core/Triangle.h"

#include "HeatTransfer/Solver/Discretisation/SurfaceTerms.h"

namespace HeatTransfer::Solver
{
    class SurfaceMapper
    {
    public:
        SurfaceMapper() = delete;

        static SurfaceTerms Map(const std::vector<Core::Triangle>& triangles,
                                const Core::BoundaryConditions& boundaryConditions,
                                const Core::Tensor3d& solidMask,
                                const Core::SimulationParameters& parameters,
                                const Core::MaterialProperties& materialProperties);

    private:
        struct Piece
        {
            Eigen::Vector3d Centre;
            double Area;
        };

        struct NearbyPoint
        {
            Eigen::Index I;
            Eigen::Index J;
            Eigen::Index K;
            double Closeness;
        };

        static constexpr double MAX_PIECE_EDGE = 1.0;

        static SurfaceTerms BuildEmptySurfaceTerms(const Core::SimulationParameters& parameters);

        static Core::Triangle ScaleToGrid(const Core::Triangle& triangle, double gridSpacing);

        static std::vector<Piece> CutIntoPieces(const Core::Triangle& triangle);

        static std::vector<NearbyPoint> FindNearbyPoints(const Core::Tensor3d& solidMask,
                                                         const Eigen::Vector3d& position);

        static void AddContribution(SurfaceTerms& surfaceTerms,
                                    const Core::SurfaceCondition& surfaceCondition,
                                    const Piece& piece,
                                    const std::vector<NearbyPoint>& points,
                                    double gridSpacing,
                                    double thermalConductivity);

        static void FixClosestPoint(SurfaceTerms& surfaceTerms,
                                    const std::vector<NearbyPoint>& points,
                                    double temperature);

        static void ShareBetweenPoints(Core::Tensor3d& tensor,
                                       const std::vector<NearbyPoint>& points,
                                       double value);
    };
}

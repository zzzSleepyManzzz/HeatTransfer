#pragma once

#include <vector>

#include "HeatTransfer/Core/MaterialProperties.h"
#include "HeatTransfer/Core/SimulationParameters.h"
#include "HeatTransfer/Core/SurfaceBoundaryConditions.h"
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
                                const Core::SurfaceBoundaryConditions& boundaryConditions,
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

        static std::vector<Piece> CutIntoPieces(const Core::Triangle& triangle);

        static std::vector<NearbyPoint> FindNearbyPoints(const Core::Tensor3d& solidMask,
                                                         const Eigen::Vector3d& position);

        static void FixClosestPoint(SurfaceTerms& surfaceTerms,
                                    const std::vector<NearbyPoint>& points,
                                    double temperature);

        static void ShareBetweenPoints(Core::Tensor3d& tensor,
                                       const std::vector<NearbyPoint>& points,
                                       double value);
    };
}

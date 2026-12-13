#pragma once

#include <vector>

#include "HeatTransfer/Core/SimulationParameters.h"
#include "HeatTransfer/Core/Tensor3d.h"
#include "HeatTransfer/Core/Triangle.h"

namespace HeatTransfer::Solver
{
    class Voxeliser
    {
    public:
        Voxeliser() = delete;

        static Core::Tensor3d BuildSolidMask(const std::vector<Core::Triangle>& triangles,
                                             const Core::SimulationParameters& parameters);

        static Core::Tensor3d BuildFullMask(const Core::SimulationParameters& parameters);

        static Core::Tensor3d BuildPointMask(const Core::Tensor3d& solidMask);

    private:
        // Used by libigl - default values used

        static constexpr int EXPANSION_ORDER = 2;
        static constexpr float ACCURACY_SCALE = 2.0f;
        static constexpr double INSIDE_THRESHOLD = 0.5;

        static Eigen::MatrixXd BuildVertices(const std::vector<Core::Triangle>& triangles);
        static Eigen::MatrixXi BuildFaces(const std::vector<Core::Triangle>& triangles);
    };
}

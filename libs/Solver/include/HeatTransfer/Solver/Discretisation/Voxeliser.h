#pragma once

#include <array>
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

        static Core::Tensor3d BuildPointMask(const Core::Tensor3d& solidMask);

    private:
        using Cell = std::array<Eigen::Index, 3>;

        // Used by libigl - default values used

        static constexpr int EXPANSION_ORDER = 2;
        static constexpr float ACCURACY_SCALE = 2.0f;
        static constexpr double INSIDE_THRESHOLD = 0.5;

        static constexpr std::size_t MAX_FLOATING_CELLS = 100;
        static constexpr double MAX_FLOATING_FRACTION = 0.01;

        static Eigen::MatrixXd BuildVertices(const std::vector<Core::Triangle>& triangles);
        static Eigen::MatrixXi BuildFaces(const std::vector<Core::Triangle>& triangles);

        static void RemoveFloatingPieces(Core::Tensor3d& solidMask);
        static std::vector<std::vector<Cell>> FindPieces(const Core::Tensor3d& solidMask);
        static std::vector<Cell> FindConnectedCells(Core::Tensor3d& unvisitedCells,
                                                    const Cell& firstCell);
        static std::size_t FindLargestPieceSize(const std::vector<std::vector<Cell>>& pieces);
        static bool IsFloating(const std::vector<Cell>& piece, std::size_t largestPieceSize);
        static void RemovePiece(Core::Tensor3d& solidMask, const std::vector<Cell>& piece);
    };
}

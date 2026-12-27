#include "HeatTransfer/Solver/Discretisation/Voxeliser.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include <igl/fast_winding_number.h>
#include <tracy/Tracy.hpp>

#include "HeatTransfer/Core/Tensor3dMapper.h"

#include "HeatTransfer/Solver/Discretisation/Stencil.h"

namespace HeatTransfer::Solver
{
    Core::Tensor3d Voxeliser::BuildSolidMask(const std::vector<Core::Triangle>& triangles,
                                             const Core::SimulationParameters& parameters)
    {
        // Creates bounding volume hierarchy for the triangles, then uses libigl's fast winding
        // number to determine which cells are inside the triangles

        ZoneScoped;

        if (triangles.empty())
            throw std::invalid_argument("No triangles to voxelise");

        igl::FastWindingNumberBVH boundingVolumeHierarchy;

        igl::fast_winding_number(BuildVertices(triangles),
                                 BuildFaces(triangles),
                                 EXPANSION_ORDER,
                                 boundingVolumeHierarchy);

        const Eigen::Index rows = parameters.Rows - 1;
        const Eigen::Index cols = parameters.Columns - 1;
        const Eigen::Index layers = parameters.Layers - 1;

        const double dx = parameters.GridSpacing;

        auto solidMask = Core::Tensor3d(rows, cols, layers);
        solidMask.setZero();

#pragma omp parallel for collapse(2) schedule(guided)
        for (Eigen::Index k = 0; k < layers; k++)
        {
            for (Eigen::Index j = 0; j < cols; j++)
            {
                for (Eigen::Index i = 0; i < rows; i++)
                {
                    const auto centre = Eigen::RowVector3d(
                        ((double)j + 0.5) * dx, ((double)i + 0.5) * dx, ((double)k + 0.5) * dx);

                    const double windingNumber =
                        igl::fast_winding_number(boundingVolumeHierarchy, ACCURACY_SCALE, centre);

                    if (std::abs(windingNumber) > INSIDE_THRESHOLD)
                    {
                        solidMask(i, j, k) = 1.0;
                    }
                }
            }
        }

        RemoveFloatingPieces(solidMask);

        return solidMask;
    }

    Eigen::MatrixXd Voxeliser::BuildVertices(const std::vector<Core::Triangle>& triangles)
    {
        // One row per vertex, holding its x, y and z coordinates

        const auto numTriangles = (Eigen::Index)triangles.size();

        auto vertices = Eigen::MatrixXd(3 * numTriangles, 3);

#pragma omp parallel for schedule(guided)
        for (Eigen::Index t = 0; t < numTriangles; t++)
        {
            for (Eigen::Index v = 0; v < 3; v++)
            {
                vertices.row(3 * t + v) = triangles[t].Vertices[v].transpose();
            }
        }

        return vertices;
    }

    Eigen::MatrixXi Voxeliser::BuildFaces(const std::vector<Core::Triangle>& triangles)
    {
        // One row per triangle, holding the indices of its 3 vertices

        const auto numTriangles = (Eigen::Index)triangles.size();

        auto faces = Eigen::MatrixXi(numTriangles, 3);

#pragma omp parallel for schedule(guided)
        for (Eigen::Index t = 0; t < numTriangles; t++)
        {
            for (Eigen::Index v = 0; v < 3; v++)
            {
                faces(t, v) = (int)(3 * t + v);
            }
        }

        return faces;
    }

    void Voxeliser::RemoveFloatingPieces(Core::Tensor3d& solidMask)
    {
        ZoneScoped;

        const auto pieces = FindPieces(solidMask);
        const std::size_t largestPieceSize = FindLargestPieceSize(pieces);

        for (const auto& piece : pieces)
        {
            if (IsFloating(piece, largestPieceSize))
            {
                RemovePiece(solidMask, piece);
            }
        }
    }

    std::vector<std::vector<Voxeliser::Cell>> Voxeliser::FindPieces(const Core::Tensor3d& solidMask)
    {
        auto unvisitedCells = solidMask;
        std::vector<std::vector<Cell>> pieces;

        for (Eigen::Index k = 0; k < solidMask.dimension(2); k++)
        {
            for (Eigen::Index j = 0; j < solidMask.dimension(1); j++)
            {
                for (Eigen::Index i = 0; i < solidMask.dimension(0); i++)
                {
                    if (unvisitedCells(i, j, k) == 1.0)
                        pieces.push_back(FindConnectedCells(unvisitedCells, {i, j, k}));
                }
            }
        }

        return pieces;
    }

    std::vector<Voxeliser::Cell> Voxeliser::FindConnectedCells(Core::Tensor3d& unvisitedCells,
                                                               const Cell& firstCell)
    {
        std::vector<Cell> connectedCells;
        std::vector<Cell> cellsToVisit = {firstCell};

        unvisitedCells(firstCell) = 0.0;

        while (!cellsToVisit.empty())
        {
            const auto currentCell = cellsToVisit.back();
            cellsToVisit.pop_back();

            connectedCells.push_back(currentCell);

            const auto [currentI, currentJ, currentK] = currentCell;

            for (Eigen::Index k = currentK - 1; k <= currentK + 1; k++)
            {
                for (Eigen::Index j = currentJ - 1; j <= currentJ + 1; j++)
                {
                    for (Eigen::Index i = currentI - 1; i <= currentI + 1; i++)
                    {
                        if (Stencil::GetCell(unvisitedCells, i, j, k) == 0.0)
                            continue;

                        unvisitedCells(i, j, k) = 0.0;
                        cellsToVisit.push_back({i, j, k});
                    }
                }
            }
        }

        return connectedCells;
    }

    std::size_t Voxeliser::FindLargestPieceSize(const std::vector<std::vector<Cell>>& pieces)
    {
        std::size_t largestPieceSize = 0;

        for (const auto& piece : pieces)
        {
            largestPieceSize = std::max(largestPieceSize, piece.size());
        }

        return largestPieceSize;
    }

    bool Voxeliser::IsFloating(const std::vector<Cell>& piece, std::size_t largestPieceSize)
    {
        const double fraction = (double)piece.size() / (double)largestPieceSize;

        return piece.size() < MAX_FLOATING_CELLS && fraction < MAX_FLOATING_FRACTION;
    }

    void Voxeliser::RemovePiece(Core::Tensor3d& solidMask, const std::vector<Cell>& piece)
    {
        for (const auto& cell : piece)
        {
            solidMask(cell) = 0.0;
        }
    }

    Core::Tensor3d Voxeliser::BuildPointMask(const Core::Tensor3d& solidMask)
    {
        // Creates a point mask from a cell mask
        // Needed as it has the same dimensions as the temperature and residual tensors, so can be
        // used to compute statistics

        ZoneScoped;

        const Eigen::Index rows = solidMask.dimension(0) + 1;
        const Eigen::Index cols = solidMask.dimension(1) + 1;
        const Eigen::Index layers = solidMask.dimension(2) + 1;

        Core::Tensor3d pointMask(rows, cols, layers);
        pointMask.setConstant(1.0);

        const bool hasSolidCells = Core::Tensor3dMapper::AsVector(solidMask).maxCoeff() > 0.0;

        if (!hasSolidCells)
            return pointMask;

#pragma omp parallel for collapse(2) schedule(guided)
        for (Eigen::Index k = 0; k < layers; k++)
        {
            for (Eigen::Index j = 0; j < cols; j++)
            {
                for (Eigen::Index i = 0; i < rows; i++)
                {
                    if (Stencil::ControlVolume(solidMask, i, j, k) == 0.0)
                    {
                        pointMask(i, j, k) = 0.0;
                    }
                }
            }
        }

        return pointMask;
    }
}

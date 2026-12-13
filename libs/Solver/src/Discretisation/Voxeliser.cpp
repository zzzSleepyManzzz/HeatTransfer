#include "HeatTransfer/Solver/Discretisation/Voxeliser.h"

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

        const double h = parameters.GridSpacing;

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
                        ((double)j + 0.5) * h, ((double)i + 0.5) * h, ((double)k + 0.5) * h);

                    const double windingNumber =
                        igl::fast_winding_number(boundingVolumeHierarchy, ACCURACY_SCALE, centre);

                    if (std::abs(windingNumber) > INSIDE_THRESHOLD)
                    {
                        solidMask(i, j, k) = 1.0;
                    }
                }
            }
        }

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

    Core::Tensor3d Voxeliser::BuildFullMask(const Core::SimulationParameters& parameters)
    {
        auto solidMask =
            Core::Tensor3d(parameters.Rows - 1, parameters.Columns - 1, parameters.Layers - 1);

        solidMask.setConstant(1.0);

        return solidMask;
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

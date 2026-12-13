#include "HeatTransfer/Visualisation/PartMask.h"

#include <limits>

#include <tracy/Tracy.hpp>

#include "HeatTransfer/Core/Tensor3dMapper.h"

#include "HeatTransfer/Solver/Discretisation/Stencil.h"

namespace HeatTransfer::Visualisation
{
    Core::Tensor3d PartMask::BuildPointMask(const Core::Tensor3d& cellMask)
    {
        ZoneScoped;

        const Eigen::Index rows = cellMask.dimension(0) + 1;
        const Eigen::Index cols = cellMask.dimension(1) + 1;
        const Eigen::Index layers = cellMask.dimension(2) + 1;

        Core::Tensor3d pointMask(rows, cols, layers);
        pointMask.setConstant(1.0);

        const bool hasSolidCells = Core::Tensor3dMapper::AsVector(cellMask).maxCoeff() > 0.0;

        if (!hasSolidCells)
            return pointMask;

        for (Eigen::Index k = 0; k < layers; k++)
        {
            for (Eigen::Index j = 0; j < cols; j++)
            {
                for (Eigen::Index i = 0; i < rows; i++)
                {
                    if (Solver::Stencil::ControlVolume(cellMask, i, j, k) == 0.0)
                    {
                        pointMask(i, j, k) = 0.0;
                    }
                }
            }
        }

        return pointMask;
    }

    double PartMask::Min(const Core::Tensor3d& field, const Core::Tensor3d& pointMask)
    {
        const auto fieldVector = Core::Tensor3dMapper::AsVector(field);
        const auto pointMaskVector = Core::Tensor3dMapper::AsVector(pointMask);

        return (pointMaskVector.array() > 0.0)
            .select(fieldVector.array(), std::numeric_limits<double>::infinity())
            .minCoeff();
    }

    double PartMask::Max(const Core::Tensor3d& field, const Core::Tensor3d& pointMask)
    {
        const auto fieldVector = Core::Tensor3dMapper::AsVector(field);
        const auto pointMaskVector = Core::Tensor3dMapper::AsVector(pointMask);

        return (pointMaskVector.array() > 0.0)
            .select(fieldVector.array(), -std::numeric_limits<double>::infinity())
            .maxCoeff();
    }

    double PartMask::Mean(const Core::Tensor3d& field, const Core::Tensor3d& pointMask)
    {
        const auto fieldVector = Core::Tensor3dMapper::AsVector(field);
        const auto pointMaskVector = Core::Tensor3dMapper::AsVector(pointMask);

        return (fieldVector.array() * pointMaskVector.array()).sum() / pointMaskVector.sum();
    }
}

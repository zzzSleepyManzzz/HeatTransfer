#include "HeatTransfer/Visualisation/PartMask.h"

#include <limits>

#include "HeatTransfer/Core/Tensor3dMapper.h"

namespace HeatTransfer::Visualisation
{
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

#include "HeatTransfer/Core/Tensor3dStatistics.h"

#include <limits>

#include "HeatTransfer/Core/Tensor3dMapper.h"

namespace HeatTransfer::Core
{
    double Tensor3dStatistics::Min(const Tensor3d& field, const Tensor3d& pointMask)
    {
        const auto fieldVector = Tensor3dMapper::AsVector(field);
        const auto pointMaskVector = Tensor3dMapper::AsVector(pointMask);

        return (pointMaskVector.array() > 0.0)
            .select(fieldVector.array(), std::numeric_limits<double>::infinity())
            .minCoeff();
    }

    double Tensor3dStatistics::Max(const Tensor3d& field, const Tensor3d& pointMask)
    {
        const auto fieldVector = Tensor3dMapper::AsVector(field);
        const auto pointMaskVector = Tensor3dMapper::AsVector(pointMask);

        return (pointMaskVector.array() > 0.0)
            .select(fieldVector.array(), -std::numeric_limits<double>::infinity())
            .maxCoeff();
    }

    double Tensor3dStatistics::Mean(const Tensor3d& field, const Tensor3d& pointMask)
    {
        const auto fieldVector = Tensor3dMapper::AsVector(field);
        const auto pointMaskVector = Tensor3dMapper::AsVector(pointMask);

        return (fieldVector.array() * pointMaskVector.array()).sum() / pointMaskVector.sum();
    }
}

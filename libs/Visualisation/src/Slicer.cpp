#include "HeatTransfer/Visualisation/Slicer.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include <tracy/Tracy.hpp>

namespace HeatTransfer::Visualisation
{
    SliceData Slicer::Slice(const Core::Tensor3d& field,
                            const Core::Tensor3d& pointMask,
                            SliceAxis axis,
                            int index,
                            int targetNumPoints)
    {
        ZoneScoped;

        const Eigen::Index rows = field.dimension(0);
        const Eigen::Index columns = field.dimension(1);
        const Eigen::Index layers = field.dimension(2);

        const Eigen::Index fixedIndex = ClampIndex(field, axis, index);

        Eigen::Index uSize = columns;
        Eigen::Index vSize = rows;

        switch (axis)
        {
            case SliceAxis::X:
                uSize = rows;
                vSize = layers;
                break;
            case SliceAxis::Y:
                uSize = columns;
                vSize = layers;
                break;
            case SliceAxis::Z:
                uSize = columns;
                vSize = rows;
                break;
        }

        const double total = (double)uSize * (double)vSize;
        const auto stride = std::max<Eigen::Index>(
            1, (Eigen::Index)std::ceil(std::sqrt(total / std::max(1, targetNumPoints))));

        const auto uIndices = SampleIndices(uSize, stride);
        const auto vIndices = SampleIndices(vSize, stride);

        SliceData slice;
        slice.UCount = (int)uIndices.size();
        slice.VCount = (int)vIndices.size();

        const auto sampleCount = uIndices.size() * vIndices.size();

        slice.Values.reserve(sampleCount);
        slice.IsInPart.reserve(sampleCount);
        slice.Xs.reserve(sampleCount);
        slice.Ys.reserve(sampleCount);
        slice.Zs.reserve(sampleCount);

        for (const auto v : vIndices)
        {
            for (const auto u : uIndices)
            {
                const auto [i, j, k] = MapToGridIndices(axis, u, v, fixedIndex);

                slice.Values.push_back(field(i, j, k));
                slice.IsInPart.push_back(pointMask(i, j, k) != 0.0);

                slice.Xs.push_back((double)j);
                slice.Ys.push_back((double)i);
                slice.Zs.push_back((double)k);
            }
        }

        return slice;
    }

    std::vector<Eigen::Index> Slicer::SampleIndices(Eigen::Index size, Eigen::Index stride)
    {
        std::vector<Eigen::Index> indices;

        for (Eigen::Index n = 0; n < size; n += stride)
            indices.push_back(n);

        if (indices.back() != size - 1)
            indices.push_back(size - 1);

        return indices;
    }

    std::array<Eigen::Index, 3> Slicer::MapToGridIndices(SliceAxis axis,
                                                         Eigen::Index u,
                                                         Eigen::Index v,
                                                         Eigen::Index fixedIndex)
    {
        // Map the in-plane (u, v) back to (row, column, layer)

        switch (axis)
        {
            case SliceAxis::X:
                return {u, fixedIndex, v};
            case SliceAxis::Y:
                return {fixedIndex, u, v};
            case SliceAxis::Z:
                return {v, u, fixedIndex};
            default:
                throw std::runtime_error("Invalid slice axis");
        }
    }

    int Slicer::ClampIndex(const Core::Tensor3d& field, SliceAxis axis, int index)
    {
        // Clamps a slice index to the field, where a negative index selects the middle slice

        const int axisSize = AxisSize(field, axis);

        if (index < 0)
            return axisSize / 2;

        return std::clamp(index, 0, axisSize - 1);
    }

    int Slicer::AxisSize(const Core::Tensor3d& field, SliceAxis axis)
    {
        // The field is indexed (row, column, layer), i.e. (Y, X, Z)

        switch (axis)
        {
            case SliceAxis::X:
                return (int)field.dimension(1);
            case SliceAxis::Y:
                return (int)field.dimension(0);
            case SliceAxis::Z:
            default:
                return (int)field.dimension(2);
        }
    }
}

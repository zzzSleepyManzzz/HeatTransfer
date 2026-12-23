#pragma once

#include <vector>

namespace HeatTransfer::Visualisation
{
    enum class SliceAxis
    {
        X = 0,
        Y = 1,
        Z = 2
    };

    struct SliceData
    {
        int UCount = 0;
        int VCount = 0;

        std::vector<double> Values;
        std::vector<bool> IsInPart;

        // Position of each sample in the 3D domain [cells]
        std::vector<double> Xs;
        std::vector<double> Ys;
        std::vector<double> Zs;

        bool IsPlane() const;
    };
}

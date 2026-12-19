#pragma once

#include "HeatTransfer/Core/Tensor3d.h"

namespace HeatTransfer::Solver
{
    class SystemMatrix
    {
    public:
        // The matrix H of the linear system H * x = b. Stores the diagonal of H and the
        // coefficients of the neighbours

        struct NeighbourCoefficients
        {
            Core::Tensor3d I;
            Core::Tensor3d J;
            Core::Tensor3d K;
        };

        // The inverse Fourier number is zero for steady state, i.e. an infinite time step
        SystemMatrix(Core::Tensor3d fixedTemperatureMask,
                     Core::Tensor3d solidMask,
                     Core::Tensor3d surfaceConductance,
                     double inverseFourierNumber = 0.0);

        const Core::Tensor3d& GetFixedTemperatureMask() const;
        const Core::Tensor3d& GetSolidMask() const;
        const NeighbourCoefficients& GetNeighbourCoefficients() const;
        const Core::Tensor3d& GetDiagonal() const;
        const Core::Tensor3d& GetSurfaceConductance() const;
        double GetInverseFourierNumber() const;

    private:
        Core::Tensor3d _fixedTemperatureMask;
        Core::Tensor3d _solidMask;
        NeighbourCoefficients _neighbourCoefficients;
        Core::Tensor3d _diagonal;
        Core::Tensor3d _surfaceConductance;
        double _inverseFourierNumber;

        void FixEmptyPoints();
        void BuildNeighbourCoefficients();
        void BuildDiagonal();
    };
}

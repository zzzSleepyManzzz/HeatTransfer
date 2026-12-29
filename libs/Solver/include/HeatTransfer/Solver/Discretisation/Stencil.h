#pragma once

#include "HeatTransfer/Core/Tensor3d.h"

#include "HeatTransfer/Solver/Discretisation/SystemMatrix.h"

namespace HeatTransfer::Solver
{
    class Stencil
    {
    public:
        Stencil() = delete;

        static constexpr double SCALE = 6.0;

        static Core::Tensor3d ComputeResidual(const Core::Tensor3d& matrix,
                                              const Core::Tensor3d& rhs,
                                              const SystemMatrix& system);

        static double LocalResidual(const Core::Tensor3d& matrix,
                                    const Core::Tensor3d& rhs,
                                    const SystemMatrix& system,
                                    Eigen::Index i,
                                    Eigen::Index j,
                                    Eigen::Index k);

        static Core::Tensor3d ComputeProduct(const Core::Tensor3d& matrix,
                                             const SystemMatrix& system);

        static double LocalProduct(const Core::Tensor3d& matrix,
                                   const SystemMatrix& system,
                                   Eigen::Index i,
                                   Eigen::Index j,
                                   Eigen::Index k);

        static double LocalSolve(const Core::Tensor3d& matrix,
                                 const Core::Tensor3d& rhs,
                                 const SystemMatrix& system,
                                 Eigen::Index i,
                                 Eigen::Index j,
                                 Eigen::Index k);

        static double
        SumNeighbours(const Core::Tensor3d& matrix,
                      const SystemMatrix::NeighbourCoefficients& neighbourCoefficients,
                      Eigen::Index i,
                      Eigen::Index j,
                      Eigen::Index k);

        static double
        SumNeighbourCoefficients(const SystemMatrix::NeighbourCoefficients& neighbourCoefficients,
                                 Eigen::Index i,
                                 Eigen::Index j,
                                 Eigen::Index k);

        static double NeighbourCoefficientI(const Core::Tensor3d& solidMask,
                                            Eigen::Index i,
                                            Eigen::Index j,
                                            Eigen::Index k);

        static double NeighbourCoefficientJ(const Core::Tensor3d& solidMask,
                                            Eigen::Index i,
                                            Eigen::Index j,
                                            Eigen::Index k);

        static double NeighbourCoefficientK(const Core::Tensor3d& solidMask,
                                            Eigen::Index i,
                                            Eigen::Index j,
                                            Eigen::Index k);

        static double ControlVolume(const Core::Tensor3d& solidMask,
                                    Eigen::Index i,
                                    Eigen::Index j,
                                    Eigen::Index k);

        static double
        GetCell(const Core::Tensor3d& solidMask, Eigen::Index i, Eigen::Index j, Eigen::Index k);

        static void ZeroFixedCells(Core::Tensor3d& matrix,
                                   const Core::Tensor3d& fixedTemperatureMask);
    };
}

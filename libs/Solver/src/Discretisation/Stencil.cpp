#include "HeatTransfer/Solver/Discretisation/Stencil.h"

#include <tracy/Tracy.hpp>

#include "HeatTransfer/Core/Tensor3dMapper.h"

namespace HeatTransfer::Solver
{
    Core::Tensor3d Stencil::ComputeResidual(const Core::Tensor3d& matrix,
                                            const Core::Tensor3d& rhs,
                                            const SystemMatrix& system)
    {
        // r = b - H * x, zero on fixed points

        ZoneScoped;

        const Eigen::Index rows = matrix.dimension(0);
        const Eigen::Index cols = matrix.dimension(1);
        const Eigen::Index layers = matrix.dimension(2);

        const auto& fixedTemperatureMask = system.GetFixedTemperatureMask();

        auto R = Core::Tensor3d(matrix.dimensions());

#pragma omp parallel for collapse(2) schedule(guided)
        for (Eigen::Index k = 0; k < layers; k++)
        {
            for (Eigen::Index j = 0; j < cols; j++)
            {
                for (Eigen::Index i = 0; i < rows; i++)
                {
                    if (fixedTemperatureMask(i, j, k))
                    {
                        R(i, j, k) = 0.0;
                        continue;
                    }

                    R(i, j, k) = LocalResidual(matrix, rhs, system, i, j, k);
                }
            }
        }

        return R;
    }

    double Stencil::LocalResidual(const Core::Tensor3d& matrix,
                                  const Core::Tensor3d& rhs,
                                  const SystemMatrix& system,
                                  Eigen::Index i,
                                  Eigen::Index j,
                                  Eigen::Index k)
    {
        // r = b - H * x
        // r = b - local product

        return rhs(i, j, k) - LocalProduct(matrix, system, i, j, k);
    }

    Core::Tensor3d Stencil::ComputeProduct(const Core::Tensor3d& matrix, const SystemMatrix& system)
    {
        ZoneScoped;

        const Eigen::Index rows = matrix.dimension(0);
        const Eigen::Index cols = matrix.dimension(1);
        const Eigen::Index layers = matrix.dimension(2);

        const auto& fixedTemperatureMask = system.GetFixedTemperatureMask();

        auto Hx = Core::Tensor3d(matrix.dimensions());

#pragma omp parallel for collapse(2) schedule(guided)
        for (Eigen::Index k = 0; k < layers; k++)
        {
            for (Eigen::Index j = 0; j < cols; j++)
            {
                for (Eigen::Index i = 0; i < rows; i++)
                {
                    if (fixedTemperatureMask(i, j, k))
                    {
                        Hx(i, j, k) = 0.0;
                        continue;
                    }

                    Hx(i, j, k) = LocalProduct(matrix, system, i, j, k);
                }
            }
        }

        return Hx;
    }

    double Stencil::LocalProduct(const Core::Tensor3d& matrix,
                                 const SystemMatrix& system,
                                 Eigen::Index i,
                                 Eigen::Index j,
                                 Eigen::Index k)
    {
        // H * x = (diagonal * x - sum of neighbours) / 6

        const auto& T = matrix;
        const auto& D = system.GetDiagonal();
        const auto& G = system.GetNeighbourCoefficients();

        return (D(i, j, k) * T(i, j, k) - SumNeighbours(T, G, i, j, k)) / SCALE;
    }

    double Stencil::LocalSolve(const Core::Tensor3d& matrix,
                               const Core::Tensor3d& rhs,
                               const SystemMatrix& system,
                               Eigen::Index i,
                               Eigen::Index j,
                               Eigen::Index k)
    {
        // x = (sum of neighbours + 6 * b) / diagonal for a single point

        const auto& T = matrix;
        const auto& D = system.GetDiagonal();
        const auto& G = system.GetNeighbourCoefficients();

        return (SumNeighbours(T, G, i, j, k) + SCALE * rhs(i, j, k)) / D(i, j, k);
    }

    double Stencil::SumNeighbours(const Core::Tensor3d& matrix,
                                  const SystemMatrix::NeighbourCoefficients& neighbourCoefficients,
                                  Eigen::Index i,
                                  Eigen::Index j,
                                  Eigen::Index k)
    {
        // Sum of the neighbours of a point, each multiplied by its coefficient
        // The coefficient with a previous neighbour is stored at that neighbour

        const Eigen::Index rows = matrix.dimension(0);
        const Eigen::Index cols = matrix.dimension(1);
        const Eigen::Index layers = matrix.dimension(2);

        const auto& T = matrix;
        const auto& G = neighbourCoefficients;

        double sum = 0.0;

        if (i > 0)
            sum += G.I(i - 1, j, k) * T(i - 1, j, k);

        if (i < rows - 1)
            sum += G.I(i, j, k) * T(i + 1, j, k);

        if (j > 0)
            sum += G.J(i, j - 1, k) * T(i, j - 1, k);

        if (j < cols - 1)
            sum += G.J(i, j, k) * T(i, j + 1, k);

        if (k > 0)
            sum += G.K(i, j, k - 1) * T(i, j, k - 1);

        if (k < layers - 1)
            sum += G.K(i, j, k) * T(i, j, k + 1);

        return sum;
    }

    double Stencil::SumNeighbourCoefficients(
        const SystemMatrix::NeighbourCoefficients& neighbourCoefficients,
        Eigen::Index i,
        Eigen::Index j,
        Eigen::Index k)
    {
        // Sum of the coefficients of the neighbours of a point

        const auto& G = neighbourCoefficients;

        const Eigen::Index rows = G.I.dimension(0);
        const Eigen::Index cols = G.I.dimension(1);
        const Eigen::Index layers = G.I.dimension(2);

        double sum = 0.0;

        if (i > 0)
            sum += G.I(i - 1, j, k);

        if (i < rows - 1)
            sum += G.I(i, j, k);

        if (j > 0)
            sum += G.J(i, j - 1, k);

        if (j < cols - 1)
            sum += G.J(i, j, k);

        if (k > 0)
            sum += G.K(i, j, k - 1);

        if (k < layers - 1)
            sum += G.K(i, j, k);

        return sum;
    }

    double Stencil::NeighbourCoefficientI(const Core::Tensor3d& solidMask,
                                          Eigen::Index i,
                                          Eigen::Index j,
                                          Eigen::Index k)
    {
        // Coefficient between point (i, j, k) and (i + 1, j, k). It is the area of the face between
        // their control volumes, as a fraction of dx^2. Each of the 4 cells around the edge joining
        // the points holds a quarter

        return (GetCell(solidMask, i, j - 1, k - 1) + GetCell(solidMask, i, j, k - 1) +
                GetCell(solidMask, i, j - 1, k) + GetCell(solidMask, i, j, k)) /
               4.0;
    }

    double Stencil::NeighbourCoefficientJ(const Core::Tensor3d& solidMask,
                                          Eigen::Index i,
                                          Eigen::Index j,
                                          Eigen::Index k)
    {
        // Coefficient between point (i, j, k) and (i, j + 1, k)

        return (GetCell(solidMask, i - 1, j, k - 1) + GetCell(solidMask, i, j, k - 1) +
                GetCell(solidMask, i - 1, j, k) + GetCell(solidMask, i, j, k)) /
               4.0;
    }

    double Stencil::NeighbourCoefficientK(const Core::Tensor3d& solidMask,
                                          Eigen::Index i,
                                          Eigen::Index j,
                                          Eigen::Index k)
    {
        // Coefficient between point (i, j, k) and (i, j, k + 1)

        return (GetCell(solidMask, i - 1, j - 1, k) + GetCell(solidMask, i, j - 1, k) +
                GetCell(solidMask, i - 1, j, k) + GetCell(solidMask, i, j, k)) /
               4.0;
    }

    double Stencil::GetCell(const Core::Tensor3d& solidMask,
                            Eigen::Index i,
                            Eigen::Index j,
                            Eigen::Index k)
    {
        // Cells outside the grid are empty

        if (i < 0 || j < 0 || k < 0 || i >= solidMask.dimension(0) || j >= solidMask.dimension(1) ||
            k >= solidMask.dimension(2))
        {
            return 0.0;
        }

        return solidMask(i, j, k);
    }

    double Stencil::ControlVolume(const Core::Tensor3d& solidMask,
                                  Eigen::Index i,
                                  Eigen::Index j,
                                  Eigen::Index k)
    {
        // Each of the 8 cells around the point holds an eighth of the control volume

        return (GetCell(solidMask, i - 1, j - 1, k - 1) + GetCell(solidMask, i, j - 1, k - 1) +
                GetCell(solidMask, i - 1, j, k - 1) + GetCell(solidMask, i, j, k - 1) +
                GetCell(solidMask, i - 1, j - 1, k) + GetCell(solidMask, i, j - 1, k) +
                GetCell(solidMask, i - 1, j, k) + GetCell(solidMask, i, j, k)) /
               8.0;
    }

    void Stencil::ZeroFixedCells(Core::Tensor3d& matrix, const Core::Tensor3d& fixedTemperatureMask)
    {
        auto M = Core::Tensor3dMapper::AsVector(matrix);
        const auto F = Core::Tensor3dMapper::AsVector(fixedTemperatureMask);

#pragma omp parallel for schedule(guided)
        for (Eigen::Index n = 0; n < M.size(); n++)
        {
            if (F[n])
            {
                M[n] = 0.0;
            }
        }
    }
}

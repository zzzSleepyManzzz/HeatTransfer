#include "HeatTransfer/Solver/Discretisation/SystemMatrix.h"

#include <utility>

#include <tracy/Tracy.hpp>

#include "HeatTransfer/Solver/Discretisation/Stencil.h"

namespace HeatTransfer::Solver
{
    SystemMatrix::SystemMatrix(Core::Tensor3d fixedTemperatureMask,
                               Core::Tensor3d solidMask,
                               const BiotNumbers& biotNumbers,
                               double inverseFourierNumber)
        : _fixedTemperatureMask(std::move(fixedTemperatureMask))
        , _solidMask(std::move(solidMask))
        , _biotNumbers(biotNumbers)
        , _inverseFourierNumber(inverseFourierNumber)
    {
        FixEmptyPoints();
        BuildNeighbourCoefficients();
        BuildDiagonal();
    }

    void SystemMatrix::FixEmptyPoints()
    {
        ZoneScoped;

        const Eigen::Index rows = _fixedTemperatureMask.dimension(0);
        const Eigen::Index cols = _fixedTemperatureMask.dimension(1);
        const Eigen::Index layers = _fixedTemperatureMask.dimension(2);

#pragma omp parallel for collapse(2) schedule(guided)
        for (Eigen::Index k = 0; k < layers; k++)
        {
            for (Eigen::Index j = 0; j < cols; j++)
            {
                for (Eigen::Index i = 0; i < rows; i++)
                {
                    if (Stencil::ControlVolume(_solidMask, i, j, k) == 0.0)
                    {
                        _fixedTemperatureMask(i, j, k) = 1.0;
                    }
                }
            }
        }
    }

    void SystemMatrix::BuildNeighbourCoefficients()
    {
        ZoneScoped;

        const Eigen::Index rows = _fixedTemperatureMask.dimension(0);
        const Eigen::Index cols = _fixedTemperatureMask.dimension(1);
        const Eigen::Index layers = _fixedTemperatureMask.dimension(2);

        const auto& dimensions = _fixedTemperatureMask.dimensions();

        _neighbourCoefficients.I = Core::Tensor3d(dimensions);
        _neighbourCoefficients.J = Core::Tensor3d(dimensions);
        _neighbourCoefficients.K = Core::Tensor3d(dimensions);

#pragma omp parallel for collapse(2) schedule(guided)
        for (Eigen::Index k = 0; k < layers; k++)
        {
            for (Eigen::Index j = 0; j < cols; j++)
            {
                for (Eigen::Index i = 0; i < rows; i++)
                {
                    _neighbourCoefficients.I(i, j, k) =
                        Stencil::NeighbourCoefficientI(_solidMask, i, j, k);
                    _neighbourCoefficients.J(i, j, k) =
                        Stencil::NeighbourCoefficientJ(_solidMask, i, j, k);
                    _neighbourCoefficients.K(i, j, k) =
                        Stencil::NeighbourCoefficientK(_solidMask, i, j, k);
                }
            }
        }
    }

    void SystemMatrix::BuildDiagonal()
    {
        // Diagonal = sum of neighbour coefficients + convection + capacity, zero on fixed points
        // Convection term = Bi * area of face, for each convective face
        // Capacity term = w / Fo, zero for steady state

        ZoneScoped;

        const Eigen::Index rows = _fixedTemperatureMask.dimension(0);
        const Eigen::Index cols = _fixedTemperatureMask.dimension(1);
        const Eigen::Index layers = _fixedTemperatureMask.dimension(2);

        const auto& dimensions = _fixedTemperatureMask.dimensions();

        _diagonal = Core::Tensor3d(dimensions);
        _diagonal.setConstant(1.0);

#pragma omp parallel for collapse(2) schedule(guided)
        for (Eigen::Index k = 0; k < layers; k++)
        {
            for (Eigen::Index j = 0; j < cols; j++)
            {
                for (Eigen::Index i = 0; i < rows; i++)
                {
                    if (_fixedTemperatureMask(i, j, k))
                        continue;

                    double diagonal =
                        Stencil::SumNeighbourCoefficients(_neighbourCoefficients, i, j, k);

                    for (const auto face : Core::Faces::ALL)
                    {
                        if (!Stencil::IsOnFace(face, dimensions, i, j, k))
                            continue;

                        const double area = Stencil::FaceArea(_solidMask, i, j, k);

                        diagonal += _biotNumbers[(size_t)face] * area;
                    }

                    diagonal += Stencil::ControlVolume(_solidMask, i, j, k) * _inverseFourierNumber;

                    _diagonal(i, j, k) = diagonal;
                }
            }
        }
    }

    const Core::Tensor3d& SystemMatrix::GetFixedTemperatureMask() const
    {
        return _fixedTemperatureMask;
    }

    const Core::Tensor3d& SystemMatrix::GetSolidMask() const
    {
        return _solidMask;
    }

    const SystemMatrix::NeighbourCoefficients& SystemMatrix::GetNeighbourCoefficients() const
    {
        return _neighbourCoefficients;
    }

    const Core::Tensor3d& SystemMatrix::GetDiagonal() const
    {
        return _diagonal;
    }

    const SystemMatrix::BiotNumbers& SystemMatrix::GetBiotNumbers() const
    {
        return _biotNumbers;
    }

    double SystemMatrix::GetInverseFourierNumber() const
    {
        return _inverseFourierNumber;
    }
}

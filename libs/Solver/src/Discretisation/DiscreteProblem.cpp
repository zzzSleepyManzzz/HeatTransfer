#include "HeatTransfer/Solver/Discretisation/DiscreteProblem.h"

#include <stdexcept>
#include <utility>

#include <tracy/Tracy.hpp>

#include "HeatTransfer/Solver/Discretisation/Stencil.h"
#include "HeatTransfer/Solver/Discretisation/SurfaceMapper.h"

namespace HeatTransfer::Solver
{
    DiscreteProblem::DiscreteProblem(const Core::SimulationParameters& parameters,
                                     const Core::MaterialProperties& materialProperties,
                                     const Core::BoundaryConditions& boundaryConditions,
                                     Core::Tensor3d solidMask,
                                     const std::vector<Core::Triangle>& partGeometry)
        : _parameters(parameters)
        , _materialProperties(materialProperties)
        , _solidMask(std::move(solidMask))
    {
        if (!boundaryConditions.IsWellPosed())
            throw std::invalid_argument("Problem is ill-posed");

        if (_solidMask.dimension(0) != parameters.Rows - 1 ||
            _solidMask.dimension(1) != parameters.Columns - 1 ||
            _solidMask.dimension(2) != parameters.Layers - 1)
            throw std::invalid_argument("Solid mask needs one cell fewer than grid points");

        _surfaceTerms = SurfaceMapper::Map(
            partGeometry, boundaryConditions, _solidMask, _parameters, _materialProperties);
    }

    const Core::Tensor3d& DiscreteProblem::GetFixedTemperatureMask() const
    {
        return _surfaceTerms.FixedTemperatureMask;
    }

    bool DiscreteProblem::HasFixedTemperature(Eigen::Index i, Eigen::Index j, Eigen::Index k) const
    {
        return _surfaceTerms.FixedTemperatureMask(i, j, k) == 1.0;
    }

    void DiscreteProblem::ApplyFixedTemperatures(Core::Tensor3d& temperature) const
    {
        ZoneScoped;

        const Eigen::Index rows = _parameters.Rows;
        const Eigen::Index cols = _parameters.Columns;
        const Eigen::Index layers = _parameters.Layers;

#pragma omp parallel for collapse(2) schedule(guided)
        for (Eigen::Index k = 0; k < layers; k++)
        {
            for (Eigen::Index j = 0; j < cols; j++)
            {
                for (Eigen::Index i = 0; i < rows; i++)
                {
                    if (HasFixedTemperature(i, j, k))
                        temperature(i, j, k) = FixedTemperature(i, j, k);
                }
            }
        }
    }

    double DiscreteProblem::FixedTemperature(Eigen::Index i, Eigen::Index j, Eigen::Index k) const
    {
        return _surfaceTerms.FixedTemperatures(i, j, k);
    }

    const Core::Tensor3d& DiscreteProblem::GetSurfaceConductance() const
    {
        return _surfaceTerms.Conductance;
    }

    double DiscreteProblem::BuildInverseFourierNumber() const
    {
        // 1 / Fo = pow(h, 2) / (alpha * dt), where alpha = k_coeff / (rho * c)

        auto h = _parameters.GridSpacing;
        auto dt = _parameters.TimeStep;
        auto k_coeff = _materialProperties.ThermalConductivity;
        auto rho = _materialProperties.Density;
        auto c = _materialProperties.SpecificHeatCapacity;

        auto alpha = k_coeff / (rho * c);

        return pow(h, 2) / (alpha * dt);
    }

    Core::Tensor3d DiscreteProblem::BuildSteadyStateRhs() const
    {
        // b = (heat generation term + heat flux term + convection term) / 6

        // heat generation term  = w * pow(h,2) * q_g / k
        // heat flux term        = sigma_flux_surfaces(a * h * q_flux / k)
        // convection term       = sigma_conv_surfaces(a * Bi * T_ambient)

        ZoneScoped;

        const Eigen::Index rows = _parameters.Rows;
        const Eigen::Index cols = _parameters.Columns;
        const Eigen::Index layers = _parameters.Layers;

        const double h_coeff = _parameters.GridSpacing;
        const double k_coeff = _materialProperties.ThermalConductivity;
        const double q_g = _materialProperties.InternalHeatGeneration;

        auto rhs = Core::Tensor3d(rows, cols, layers);
        rhs.setZero();

#pragma omp parallel for collapse(2) schedule(guided)
        for (Eigen::Index k = 0; k < layers; k++)
        {
            for (Eigen::Index j = 0; j < cols; j++)
            {
                for (Eigen::Index i = 0; i < rows; i++)
                {
                    if (HasFixedTemperature(i, j, k))
                        continue;

                    double b = 0;

                    double w = Stencil::ControlVolume(_solidMask, i, j, k);
                    double heatGenerationTerm = w * pow(h_coeff, 2) * q_g / k_coeff;

                    b += heatGenerationTerm;

                    b += _surfaceTerms.HeatInput(i, j, k);

                    rhs(i, j, k) = b / Stencil::SCALE;
                }
            }
        }

        return rhs;
    }

    Core::Tensor3d DiscreteProblem::BuildHeatCapacity() const
    {
        // Capacity = w / Fo, the scaled heat capacity of each point for one time step

        ZoneScoped;

        const Eigen::Index rows = _parameters.Rows;
        const Eigen::Index cols = _parameters.Columns;
        const Eigen::Index layers = _parameters.Layers;

        const double inverseFourierNumber = BuildInverseFourierNumber();

        auto capacity = Core::Tensor3d(rows, cols, layers);

#pragma omp parallel for collapse(2) schedule(guided)
        for (Eigen::Index k = 0; k < layers; k++)
        {
            for (Eigen::Index j = 0; j < cols; j++)
            {
                for (Eigen::Index i = 0; i < rows; i++)
                {
                    capacity(i, j, k) =
                        Stencil::ControlVolume(_solidMask, i, j, k) * inverseFourierNumber;
                }
            }
        }

        return capacity;
    }
}

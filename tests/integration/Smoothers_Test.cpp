#include <catch2/catch_all.hpp>
#include <cmath>
#include <iostream>
#include <memory>
#include <optional>

#include "HeatTransfer/Core/BoundaryConditions.h"
#include "HeatTransfer/Core/MaterialProperties.h"
#include "HeatTransfer/Core/SimulationParameters.h"
#include "HeatTransfer/Core/Smoother.h"
#include "HeatTransfer/Core/Tensor3dMapper.h"

#include "HeatTransfer/Solver/MultigridPreconditionedConjugateGradientSolver.h"

#include "TestBox.h"

namespace HeatTransfer::Tests
{
    TEST_CASE("Each smoother converges to requested tolerance")
    {
        using enum HeatTransfer::Core::Smoother;

        const auto smoother =
            GENERATE(JACOBI, GAUSS_SEIDEL, SUCCESSIVE_OVER_RELAXATION, RED_BLACK_SOR);

        CAPTURE(smoother);

        HeatTransfer::Core::BoundaryConditions boundaryConditions =
            TestBox::BuildBoundaryConditions(
                HeatTransfer::Core::SurfaceCondition::FixedTemperature(350.0),
                HeatTransfer::Core::SurfaceCondition::FixedTemperature(250.0),
                HeatTransfer::Core::SurfaceCondition::Insulated());

        HeatTransfer::Core::MaterialProperties materialProperties =
            HeatTransfer::Core::MaterialProperties::Default();

        HeatTransfer::Core::SimulationParameters parameters = {.Rows = 100,
                                                               .Columns = 100,
                                                               .Layers = 20,
                                                               .ResidualTolerance = 1e-1,
                                                               .ErrorTolerance = 1e-6,
                                                               .RelaxationFactor = 1.7,
                                                               .MaxIterations = 1000,
                                                               .Smoother = smoother,
                                                               .GridSpacing = 0.01};

        auto solver =
            std::make_shared<HeatTransfer::Solver::MultigridPreconditionedConjugateGradientSolver>(
                parameters,
                materialProperties,
                boundaryConditions,
                std::nullopt,
                TestBox::BuildTriangles(parameters));

        solver->ComputeSteadyStateSimulation();

        const auto& residuals = solver->GetResidualMetrics();

        REQUIRE_FALSE(residuals.empty());

        SECTION("Sanity check for residuals array")
        {
            for (auto i = 1u; i < residuals.size(); i++)
            {
                REQUIRE(residuals[i]->Iteration > residuals[i - 1]->Iteration);
                REQUIRE(residuals[i]->ResidualMax >= 0.0);
                REQUIRE(residuals[i]->ResidualMean >= 0.0);
                REQUIRE(residuals[i]->ResidualRMS >= 0.0);
            }
        }

        SECTION("Max residual should be below tolerance")
        {
            REQUIRE(residuals.back()->ResidualMax <= parameters.ResidualTolerance);
        }
    }

    TEST_CASE("Each smoother with Dirichlet Conditions compared with analytical solution")
    {
        using enum HeatTransfer::Core::Smoother;

        const auto smoother =
            GENERATE(JACOBI, GAUSS_SEIDEL, SUCCESSIVE_OVER_RELAXATION, RED_BLACK_SOR);

        CAPTURE(smoother);

        HeatTransfer::Core::BoundaryConditions boundaryConditions =
            TestBox::BuildBoundaryConditions(
                HeatTransfer::Core::SurfaceCondition::FixedTemperature(350.0),
                HeatTransfer::Core::SurfaceCondition::FixedTemperature(250.0),
                HeatTransfer::Core::SurfaceCondition::Insulated());

        HeatTransfer::Core::MaterialProperties materialProperties =
            HeatTransfer::Core::MaterialProperties::Default();
        materialProperties.InternalHeatGeneration = 1e5;

        HeatTransfer::Core::SimulationParameters parameters = {.Rows = 100,
                                                               .Columns = 100,
                                                               .Layers = 20,
                                                               .ResidualTolerance = 1e-9,
                                                               .ErrorTolerance = 1e-9,
                                                               .RelaxationFactor = 1.7,
                                                               .MaxIterations = 1000,
                                                               .Smoother = smoother,
                                                               .GridSpacing = 0.01};

        auto solver =
            std::make_shared<HeatTransfer::Solver::MultigridPreconditionedConjugateGradientSolver>(
                parameters,
                materialProperties,
                boundaryConditions,
                std::nullopt,
                TestBox::BuildTriangles(parameters));

        solver->ComputeSteadyStateSimulation();

        const double length = (parameters.Columns - 1) * parameters.GridSpacing;
        const double q_g = materialProperties.InternalHeatGeneration;
        const double k = materialProperties.ThermalConductivity;

        const auto exactTemperature = TestBox::BuildTemperatureAlongLength(
            parameters,
            [&](double x)
            { return 350.0 - 100.0 * x / length + q_g * x * (length - x) / (2.0 * k); });

        const auto T =
            HeatTransfer::Core::Tensor3dMapper::AsVector(*solver->GetTemperatureTensor());
        const auto exactT = HeatTransfer::Core::Tensor3dMapper::AsVector(exactTemperature);

        REQUIRE((T - exactT).cwiseAbs().maxCoeff() == Catch::Approx(0.0).margin(1e-6));
    }
}

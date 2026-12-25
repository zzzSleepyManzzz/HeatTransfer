#include <catch2/catch_all.hpp>
#include <cmath>
#include <iostream>
#include <memory>
#include <optional>

#include "HeatTransfer/Core/BoundaryConditions.h"
#include "HeatTransfer/Core/MaterialProperties.h"
#include "HeatTransfer/Core/SimulationParameters.h"

#include "HeatTransfer/Solver/MultigridPreconditionedConjugateGradientSolver.h"

#include "TestBox.h"

namespace HeatTransfer::Tests
{
    TEST_CASE("Successive over relaxation converges to requested tolerance")
    {
        HeatTransfer::Core::BoundaryConditions boundaryConditions =
            TestBox::BuildBoundaryConditions(
                HeatTransfer::Core::SurfaceCondition::FixedTemperature(350.0),
                HeatTransfer::Core::SurfaceCondition::FixedTemperature(250.0),
                HeatTransfer::Core::SurfaceCondition::Insulated());

        HeatTransfer::Core::MaterialProperties materialProperties =
            HeatTransfer::Core::MaterialProperties::Default();

        HeatTransfer::Core::SimulationParameters parameters = {
            .Rows = 100,
            .Columns = 100,
            .Layers = 20,
            .ResidualTolerance = 1e-1,
            .ErrorTolerance = 1e-6,
            .RelaxationFactor = 1.7,
            .MaxIterations = 1000,
            .Smoother = HeatTransfer::Core::Smoother::SUCCESSIVE_OVER_RELAXATION,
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

    TEST_CASE(
        "Successive over relaxation with Dirichlet Conditions compared with analytical solution")
    {
        // Not implemented yet
    }
}

#include <catch2/catch_all.hpp>
#include <memory>
#include <optional>

#include "HeatTransfer/Core/BoundaryConditions.h"
#include "HeatTransfer/Core/MaterialProperties.h"
#include "HeatTransfer/Core/SimulationParameters.h"
#include "HeatTransfer/Core/Smoother.h"

#include "HeatTransfer/Solver/MultigridPreconditionedConjugateGradientSolver.h"

#include "TestBox.h"

namespace
{
    int NumIterations(HeatTransfer::Core::Smoother type,
                      HeatTransfer::Core::SimulationParameters parameters,
                      HeatTransfer::Core::MaterialProperties materialProperties,
                      HeatTransfer::Core::BoundaryConditions boundaryConditions)
    {
        parameters.Smoother = type;

        auto solver =
            std::make_shared<HeatTransfer::Solver::MultigridPreconditionedConjugateGradientSolver>(
                parameters,
                materialProperties,
                boundaryConditions,
                std::nullopt,
                HeatTransfer::Tests::TestBox::BuildTriangles(parameters));

        solver->ComputeSteadyStateSimulation();
        return (int)solver->GetResidualMetrics().size();
    }
}

namespace HeatTransfer::Tests
{
    TEST_CASE("SOR converges faster than GS and Jacobi")
    {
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
                                                               .RelaxationFactor = 1.7,
                                                               .MaxIterations = 1000,
                                                               .GridSpacing = 0.01};

        auto numIterationsJacobi = NumIterations(HeatTransfer::Core::Smoother::JACOBI,
                                                 parameters,
                                                 materialProperties,
                                                 boundaryConditions);

        auto numIterationsGaussSeidel = NumIterations(HeatTransfer::Core::Smoother::GAUSS_SEIDEL,
                                                      parameters,
                                                      materialProperties,
                                                      boundaryConditions);

        auto numIterationsSuccessiveOverRelaxation =
            NumIterations(HeatTransfer::Core::Smoother::SUCCESSIVE_OVER_RELAXATION,
                          parameters,
                          materialProperties,
                          boundaryConditions);

        REQUIRE(numIterationsGaussSeidel < numIterationsJacobi);
        REQUIRE(numIterationsSuccessiveOverRelaxation < numIterationsGaussSeidel);
    }
}

#include <catch2/catch_all.hpp>
#include <memory>
#include <optional>
#include <stop_token>
#include <vector>

#include "HeatTransfer/Core/BoundaryConditions.h"
#include "HeatTransfer/Core/InitialConditions.h"
#include "HeatTransfer/Core/MaterialProperties.h"
#include "HeatTransfer/Core/SimulationParameters.h"
#include "HeatTransfer/Core/Tensor3dMapper.h"

#include "HeatTransfer/Solver/MultigridPreconditionedConjugateGradientSolver.h"

#include "TestBox.h"

namespace HeatTransfer::Tests
{
    TEST_CASE("Transient simulation stores a snapshot for each time step")
    {
        HeatTransfer::Core::BoundaryConditions boundaryConditions =
            TestBox::BuildBoundaryConditions(
                HeatTransfer::Core::SurfaceCondition::FixedTemperature(350.0),
                HeatTransfer::Core::SurfaceCondition::FixedTemperature(250.0),
                HeatTransfer::Core::SurfaceCondition::Insulated());

        HeatTransfer::Core::MaterialProperties materialProperties =
            HeatTransfer::Core::MaterialProperties::Default();

        HeatTransfer::Core::InitialConditions initialConditions =
            HeatTransfer::Core::InitialConditions::Default();

        HeatTransfer::Core::SimulationParameters parameters = {.Rows = 20,
                                                               .Columns = 20,
                                                               .Layers = 20,
                                                               .ResidualTolerance = 1e-3,
                                                               .ErrorTolerance = 1e-6,
                                                               .RelaxationFactor = 1.7,
                                                               .MaxIterations = 1000,
                                                               .GridSpacing = 0.01,
                                                               .TimeStep = 100.0,
                                                               .NumberOfTimeSteps = 5};

        auto solver =
            std::make_shared<HeatTransfer::Solver::MultigridPreconditionedConjugateGradientSolver>(
                parameters,
                materialProperties,
                boundaryConditions,
                initialConditions,
                TestBox::BuildTriangles(parameters));

        solver->ComputeTransientSimulation();

        const auto& temperatureSnapshots = solver->GetTemperatureSnapshots();
        const auto& residualSnapshots = solver->GetResidualSnapshots();

        // Small enough grid for the snapshots to keep every point
        REQUIRE(solver->GetSnapshotStride() == 1);

        SECTION("One snapshot for the initial temperature and one for each time step")
        {
            REQUIRE(temperatureSnapshots.size() == (size_t)parameters.NumberOfTimeSteps + 1);
            REQUIRE(residualSnapshots.size() == (size_t)parameters.NumberOfTimeSteps + 1);
        }

        SECTION("First snapshot is the initial temperature with the fixed temperatures applied")
        {
            const auto& initialTemperature = *temperatureSnapshots.front();

            REQUIRE(initialTemperature(10, 10, 10) == initialConditions.Temperature);
            REQUIRE(initialTemperature(10, 0, 10) == 350.0);
            REQUIRE(initialTemperature(10, 19, 10) == 250.0);
        }

        SECTION("First residual snapshot is zero")
        {
            const auto R = HeatTransfer::Core::Tensor3dMapper::AsVector(*residualSnapshots.front());

            REQUIRE(R.cwiseAbs().maxCoeff() == 0.0);
        }

        SECTION("Last snapshot is the final temperature")
        {
            const auto snapshot =
                HeatTransfer::Core::Tensor3dMapper::AsVector(*temperatureSnapshots.back());
            const auto T =
                HeatTransfer::Core::Tensor3dMapper::AsVector(*solver->GetTemperatureTensor());

            REQUIRE((snapshot - T).cwiseAbs().maxCoeff() == 0.0);
        }
    }

    TEST_CASE("Transient simulation calls back after each time step")
    {
        HeatTransfer::Core::BoundaryConditions boundaryConditions =
            TestBox::BuildBoundaryConditions(
                HeatTransfer::Core::SurfaceCondition::FixedTemperature(350.0),
                HeatTransfer::Core::SurfaceCondition::FixedTemperature(250.0),
                HeatTransfer::Core::SurfaceCondition::Insulated());

        HeatTransfer::Core::MaterialProperties materialProperties =
            HeatTransfer::Core::MaterialProperties::Default();

        HeatTransfer::Core::InitialConditions initialConditions =
            HeatTransfer::Core::InitialConditions::Default();

        HeatTransfer::Core::SimulationParameters parameters = {.Rows = 20,
                                                               .Columns = 20,
                                                               .Layers = 20,
                                                               .ResidualTolerance = 1e-3,
                                                               .ErrorTolerance = 1e-6,
                                                               .RelaxationFactor = 1.7,
                                                               .MaxIterations = 1000,
                                                               .GridSpacing = 0.01,
                                                               .TimeStep = 100.0,
                                                               .NumberOfTimeSteps = 5};

        auto solver =
            std::make_shared<HeatTransfer::Solver::MultigridPreconditionedConjugateGradientSolver>(
                parameters,
                materialProperties,
                boundaryConditions,
                initialConditions,
                TestBox::BuildTriangles(parameters));

        std::vector<int> timeSteps;

        SECTION("Callback is called once after each time step, in order")
        {
            auto onTimeStep = [&]() { timeSteps.push_back(solver->GetCurrentTimeStep()); };

            solver->ComputeTransientSimulation({}, onTimeStep);

            REQUIRE(timeSteps == std::vector<int>{1, 2, 3, 4, 5});
        }

        SECTION("Stopping in the callback ends the simulation before the next time step")
        {
            std::stop_source stopSource;

            auto onTimeStep = [&]()
            {
                timeSteps.push_back(solver->GetCurrentTimeStep());

                if (timeSteps.size() == 2)
                    stopSource.request_stop();
            };

            solver->ComputeTransientSimulation(stopSource.get_token(), onTimeStep);

            REQUIRE(timeSteps == std::vector<int>{1, 2});
            REQUIRE(solver->GetTemperatureSnapshots().size() == 3u);
        }
    }

    TEST_CASE("Transient simulation keeps a uniform temperature constant")
    {
        // Every boundary is in equilibrium with the initial temperature, so nothing should change

        HeatTransfer::Core::BoundaryConditions boundaryConditions =
            TestBox::BuildBoundaryConditions(
                HeatTransfer::Core::SurfaceCondition::FixedTemperature(300.0),
                HeatTransfer::Core::SurfaceCondition::FixedTemperature(300.0),
                HeatTransfer::Core::SurfaceCondition::Convection(10.0, 300.0));

        HeatTransfer::Core::MaterialProperties materialProperties =
            HeatTransfer::Core::MaterialProperties::Default();

        HeatTransfer::Core::InitialConditions initialConditions = {.Temperature = 300.0};

        HeatTransfer::Core::SimulationParameters parameters = {.Rows = 20,
                                                               .Columns = 20,
                                                               .Layers = 20,
                                                               .ResidualTolerance = 1e-3,
                                                               .ErrorTolerance = 1e-6,
                                                               .RelaxationFactor = 1.7,
                                                               .MaxIterations = 1000,
                                                               .GridSpacing = 0.01,
                                                               .TimeStep = 100.0,
                                                               .NumberOfTimeSteps = 5};

        auto solver =
            std::make_shared<HeatTransfer::Solver::MultigridPreconditionedConjugateGradientSolver>(
                parameters,
                materialProperties,
                boundaryConditions,
                initialConditions,
                TestBox::BuildTriangles(parameters));

        solver->ComputeTransientSimulation();

        const auto T =
            HeatTransfer::Core::Tensor3dMapper::AsVector(*solver->GetTemperatureTensor());

        REQUIRE((T.array() - 300.0).abs().maxCoeff() == Catch::Approx(0.0).margin(1e-6));
    }

    TEST_CASE("Transient simulation with a very large time step gives the steady state")
    {
        HeatTransfer::Core::BoundaryConditions boundaryConditions =
            TestBox::BuildBoundaryConditions(
                HeatTransfer::Core::SurfaceCondition::FixedTemperature(350.0),
                HeatTransfer::Core::SurfaceCondition::FixedTemperature(250.0),
                HeatTransfer::Core::SurfaceCondition::Insulated());

        HeatTransfer::Core::MaterialProperties materialProperties =
            HeatTransfer::Core::MaterialProperties::Default();

        HeatTransfer::Core::InitialConditions initialConditions =
            HeatTransfer::Core::InitialConditions::Default();

        HeatTransfer::Core::SimulationParameters parameters = {.Rows = 20,
                                                               .Columns = 20,
                                                               .Layers = 20,
                                                               .ResidualTolerance = 1e-8,
                                                               .ErrorTolerance = 1e-12,
                                                               .RelaxationFactor = 1.7,
                                                               .MaxIterations = 1000,
                                                               .GridSpacing = 0.01,
                                                               .TimeStep = 1e12,
                                                               .NumberOfTimeSteps = 1};

        auto steadyStateSolver =
            std::make_shared<HeatTransfer::Solver::MultigridPreconditionedConjugateGradientSolver>(
                parameters,
                materialProperties,
                boundaryConditions,
                std::nullopt,
                TestBox::BuildTriangles(parameters));

        auto transientSolver =
            std::make_shared<HeatTransfer::Solver::MultigridPreconditionedConjugateGradientSolver>(
                parameters,
                materialProperties,
                boundaryConditions,
                initialConditions,
                TestBox::BuildTriangles(parameters));

        steadyStateSolver->ComputeSteadyStateSimulation();
        transientSolver->ComputeTransientSimulation();

        const auto steadyState = HeatTransfer::Core::Tensor3dMapper::AsVector(
            *steadyStateSolver->GetTemperatureTensor());
        const auto transient =
            HeatTransfer::Core::Tensor3dMapper::AsVector(*transientSolver->GetTemperatureTensor());

        REQUIRE((transient - steadyState).cwiseAbs().maxCoeff() == Catch::Approx(0.0).margin(1e-6));
    }
}

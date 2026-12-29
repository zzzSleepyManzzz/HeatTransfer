#include <catch2/catch_all.hpp>

#include <memory>
#include <optional>
#include <vector>

#include "HeatTransfer/Core/BoundaryConditions.h"
#include "HeatTransfer/Core/MaterialProperties.h"
#include "HeatTransfer/Core/SimulationParameters.h"
#include "HeatTransfer/Core/Tensor3dMapper.h"
#include "HeatTransfer/Core/Triangle.h"

#include "HeatTransfer/Solver/MultigridPreconditionedConjugateGradientSolver.h"

#include "TestBox.h"

namespace HeatTransfer::Tests
{
    TEST_CASE("Cube with a fixed temperature on the left and a heat flux on the right")
    {
        using HeatTransfer::Core::SurfaceCondition;
        using HeatTransfer::Core::Triangle;
        using HeatTransfer::Solver::MultigridPreconditionedConjugateGradientSolver;

        // 1 m cube, two triangles per side
        const std::vector<Triangle> cube = {{{{{0, 0, 0}, {0, 0, 1}, {0, 1, 1}}}}, // Left
                                            {{{{0, 0, 0}, {0, 1, 1}, {0, 1, 0}}}},
                                            {{{{1, 0, 0}, {1, 1, 0}, {1, 1, 1}}}}, // Right
                                            {{{{1, 0, 0}, {1, 1, 1}, {1, 0, 1}}}},
                                            {{{{0, 0, 0}, {1, 0, 0}, {1, 0, 1}}}}, // Other sides
                                            {{{{0, 0, 0}, {1, 0, 1}, {0, 0, 1}}}},
                                            {{{{0, 1, 0}, {0, 1, 1}, {1, 1, 1}}}},
                                            {{{{0, 1, 0}, {1, 1, 1}, {1, 1, 0}}}},
                                            {{{{0, 0, 0}, {0, 1, 0}, {1, 1, 0}}}},
                                            {{{{0, 0, 0}, {1, 1, 0}, {1, 0, 0}}}},
                                            {{{{0, 0, 1}, {1, 0, 1}, {1, 1, 1}}}},
                                            {{{{0, 0, 1}, {1, 1, 1}, {0, 1, 1}}}}};

        auto parameters = HeatTransfer::Core::SimulationParameters::Default();
        parameters.Rows = 21;
        parameters.Columns = 21;
        parameters.Layers = 21;
        parameters.GridSpacing = 0.05;

        HeatTransfer::Core::MaterialProperties materialProperties = {.ThermalConductivity = 10.0};

        HeatTransfer::Core::BoundaryConditions boundaryConditions = {
            .SurfaceIds = {0, 0, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2},
            .SurfaceConditions = {SurfaceCondition::FixedTemperature(300),
                                  SurfaceCondition::HeatFluxIn(1000),
                                  SurfaceCondition::Insulated()}};

        MultigridPreconditionedConjugateGradientSolver solver(
            parameters, materialProperties, boundaryConditions, std::nullopt, cube);

        solver.ComputeSteadyStateSimulation();

        const auto& temperature = *solver.GetTemperatureTensor();

        // T(x) = 300 + q * x / k = 300 + 1000 * x / 10
        REQUIRE(temperature(10, 0, 10) == Catch::Approx(300.0).margin(0.5));
        REQUIRE(temperature(10, 10, 10) == Catch::Approx(350.0).margin(0.5));
        REQUIRE(temperature(10, 20, 10) == Catch::Approx(400.0).margin(0.5));
    }

    TEST_CASE("Box with a fixed temperature on the left and convection on the right is linear")
    {
        HeatTransfer::Core::BoundaryConditions boundaryConditions =
            TestBox::BuildBoundaryConditions(
                HeatTransfer::Core::SurfaceCondition::FixedTemperature(300.0),
                HeatTransfer::Core::SurfaceCondition::Convection(1000.0, 400.0),
                HeatTransfer::Core::SurfaceCondition::Insulated());

        HeatTransfer::Core::MaterialProperties materialProperties =
            HeatTransfer::Core::MaterialProperties::Default();

        HeatTransfer::Core::SimulationParameters parameters = {.Rows = 20,
                                                               .Columns = 41,
                                                               .Layers = 20,
                                                               .ResidualTolerance = 1e-9,
                                                               .ErrorTolerance = 1e-9,
                                                               .RelaxationFactor = 1.7,
                                                               .MaxIterations = 1000,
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
        const double k = materialProperties.ThermalConductivity;
        const double h = 1000.0;
        const double slope = h * (400.0 - 300.0) / (k + h * length);

        const auto exactTemperature = TestBox::BuildTemperatureAlongLength(
            parameters, [&](double x) { return 300.0 + slope * x; });

        const auto T =
            HeatTransfer::Core::Tensor3dMapper::AsVector(*solver->GetTemperatureTensor());
        const auto exactT = HeatTransfer::Core::Tensor3dMapper::AsVector(exactTemperature);

        REQUIRE((T - exactT).cwiseAbs().maxCoeff() == Catch::Approx(0.0).margin(0.1));
    }
}

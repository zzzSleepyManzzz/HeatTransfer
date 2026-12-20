#include <catch2/catch_all.hpp>

#include <optional>
#include <vector>

#include "HeatTransfer/Core/BoundaryConditions.h"
#include "HeatTransfer/Core/MaterialProperties.h"
#include "HeatTransfer/Core/SimulationParameters.h"
#include "HeatTransfer/Core/Triangle.h"

#include "HeatTransfer/Solver/MultigridPreconditionedConjugateGradientSolver.h"

namespace HeatTransfer::Tests
{
    TEST_CASE("Cube with a fixed temperature on the left and a heat flux on the right")
    {
        using HeatTransfer::Core::FaceBoundaryCondition;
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

        HeatTransfer::Core::BoundaryConditions boundaryConditions;
        boundaryConditions.PartSurfaces = {
            .SurfaceIds = {0, 0, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2},
            .Surfaces = {FaceBoundaryCondition::FixedTemperature(300),
                         FaceBoundaryCondition::HeatFluxIn(1000),
                         FaceBoundaryCondition::Insulated()}};

        MultigridPreconditionedConjugateGradientSolver solver(
            parameters, materialProperties, boundaryConditions, std::nullopt, cube);

        solver.ComputeSteadyStateSimulation();

        const auto& temperature = *solver.GetTemperatureTensor();

        // T(x) = 300 + q * x / k = 300 + 1000 * x / 10
        REQUIRE(temperature(10, 0, 10) == Catch::Approx(300.0).margin(0.5));
        REQUIRE(temperature(10, 10, 10) == Catch::Approx(350.0).margin(0.5));
        REQUIRE(temperature(10, 20, 10) == Catch::Approx(400.0).margin(0.5));
    }
}

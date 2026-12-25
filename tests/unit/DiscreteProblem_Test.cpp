#include <catch2/catch_all.hpp>

#include "HeatTransfer/Core/BoundaryConditions.h"
#include "HeatTransfer/Core/MaterialProperties.h"
#include "HeatTransfer/Core/SimulationParameters.h"
#include "HeatTransfer/Core/Tensor3dMapper.h"

#include "HeatTransfer/Solver/Discretisation/DiscreteProblem.h"
#include "HeatTransfer/Solver/Discretisation/Voxeliser.h"

#include "TestBox.h"

namespace HeatTransfer::Tests
{
    TEST_CASE("Discrete problem should build the transient terms")
    {
        using HeatTransfer::Core::Tensor3dMapper;
        using HeatTransfer::Solver::DiscreteProblem;
        using HeatTransfer::Solver::Voxeliser;

        HeatTransfer::Core::BoundaryConditions boundaryCondition = TestBox::BuildBoundaryConditions(
            HeatTransfer::Core::SurfaceCondition::FixedTemperature(350.0),
            HeatTransfer::Core::SurfaceCondition::FixedTemperature(250.0),
            HeatTransfer::Core::SurfaceCondition::Insulated());

        HeatTransfer::Core::MaterialProperties materialProperties = {
            .ThermalConductivity = 2.0, .Density = 1.0, .SpecificHeatCapacity = 4.0};

        HeatTransfer::Core::SimulationParameters parameters = {
            .Rows = 4, .Columns = 5, .Layers = 6, .GridSpacing = 0.1, .TimeStep = 0.01};

        const auto problem = DiscreteProblem(parameters,
                                             materialProperties,
                                             boundaryCondition,
                                             Voxeliser::BuildFullMask(parameters),
                                             TestBox::BuildTriangles(parameters));

        SECTION("Inverse Fourier number is pow(h, 2) / (alpha * dt)")
        {
            // Formulas:
            // alpha = k / (rho * c) = 2 / (1 * 4) = 0.5
            // 1 / Fo = pow(h, 2) / (alpha * dt) = pow(0.1, 2) / (0.5 * 0.01) = 2

            REQUIRE(problem.BuildInverseFourierNumber() == Catch::Approx(2.0));
        }

        SECTION("Heat capacity is the control volume over the Fourier number")
        {
            const auto heatCapacity = problem.BuildHeatCapacity();

            REQUIRE(heatCapacity(1, 1, 1) == Catch::Approx(2.0));  // Interior
            REQUIRE(heatCapacity(0, 1, 1) == Catch::Approx(1.0));  // Face
            REQUIRE(heatCapacity(0, 0, 1) == Catch::Approx(0.5));  // Edge
            REQUIRE(heatCapacity(0, 0, 0) == Catch::Approx(0.25)); // Corner
        }

        SECTION("Total heat capacity is the volume over the Fourier number")
        {
            const auto heatCapacity = problem.BuildHeatCapacity();

            // Volume = 3 * 4 * 5 cells = 60
            // Inverse Fourier number = 2
            // Total heat capacity = volume / Fo = 60 / (1/2) = 120
            REQUIRE(Tensor3dMapper::AsVector(heatCapacity).sum() == Catch::Approx(120.0));
        }
    }
}

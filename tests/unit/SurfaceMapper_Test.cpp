#include <catch2/catch_all.hpp>

#include <vector>

#include "HeatTransfer/Core/MaterialProperties.h"
#include "HeatTransfer/Core/SimulationParameters.h"
#include "HeatTransfer/Core/Tensor3dMapper.h"
#include "HeatTransfer/Core/Triangle.h"

#include "HeatTransfer/Solver/Discretisation/SurfaceMapper.h"
#include "HeatTransfer/Solver/Discretisation/Voxeliser.h"

namespace HeatTransfer::Tests
{
    TEST_CASE("Surface mapper should put boundary conditions on the grid points of a wall")
    {
        using HeatTransfer::Core::FaceBoundaryCondition;
        using HeatTransfer::Core::Tensor3dMapper;
        using HeatTransfer::Core::Triangle;
        using HeatTransfer::Solver::SurfaceMapper;
        using HeatTransfer::Solver::Voxeliser;

        // Right wall of a 1 m cube, 10 x 10 cells
        const std::vector<Triangle> wall = {{{{{1, 0, 0}, {1, 1, 0}, {1, 1, 1}}}},
                                            {{{{1, 0, 0}, {1, 1, 1}, {1, 0, 1}}}}};

        HeatTransfer::Core::SimulationParameters parameters = {
            .Rows = 11, .Columns = 11, .Layers = 11, .GridSpacing = 0.1};

        HeatTransfer::Core::MaterialProperties materialProperties = {.ThermalConductivity = 1.0};

        auto map = [&](const FaceBoundaryCondition& boundaryCondition)
        {
            return SurfaceMapper::Map(wall,
                                      {.SurfaceIds = {0, 0}, .Surfaces = {boundaryCondition}},
                                      Voxeliser::BuildFullMask(parameters),
                                      parameters,
                                      materialProperties);
        };

        SECTION("Convection")
        {
            // Bi = h_coeff * h / k_coeff = 10 * 0.1 / 1 = 1, over 100 cells
            const auto surfaceTerms = map(FaceBoundaryCondition::Convection(10.0, 300.0));

            REQUIRE(Tensor3dMapper::AsVector(surfaceTerms.Conductance).sum() ==
                    Catch::Approx(100.0));
        }

        SECTION("Fixed temperature")
        {
            const auto surfaceTerms = map(FaceBoundaryCondition::FixedTemperature(350.0));

            REQUIRE(surfaceTerms.FixedTemperatures(5, 10, 5) == 350.0); // On the wall
            REQUIRE(surfaceTerms.FixedTemperatures(5, 5, 5) == 0.0);    // Middle of the cube
        }
    }
}

#include <catch2/catch_all.hpp>

#include "HeatTransfer/Core/BoundaryConditions.h"
#include "HeatTransfer/Core/MaterialProperties.h"
#include "HeatTransfer/Core/SimulationParameters.h"

#include "HeatTransfer/Solver/Discretisation/DiscreteProblem.h"
#include "HeatTransfer/Solver/Discretisation/SystemMatrix.h"
#include "HeatTransfer/Solver/Discretisation/Voxeliser.h"

#include "TestBox.h"

namespace HeatTransfer::Tests
{
    TEST_CASE("System matrix should add the heat capacity to the diagonal")
    {
        using HeatTransfer::Solver::DiscreteProblem;
        using HeatTransfer::Solver::SystemMatrix;
        using HeatTransfer::Solver::Voxeliser;

        HeatTransfer::Core::BoundaryConditions boundaryConditions =
            TestBox::BuildBoundaryConditions(
                HeatTransfer::Core::SurfaceCondition::FixedTemperature(350.0),
                HeatTransfer::Core::SurfaceCondition::FixedTemperature(250.0),
                HeatTransfer::Core::SurfaceCondition::Insulated());

        HeatTransfer::Core::MaterialProperties materialProperties =
            HeatTransfer::Core::MaterialProperties::Default();

        HeatTransfer::Core::SimulationParameters parameters = {
            .Rows = 8, .Columns = 8, .Layers = 8, .GridSpacing = 0.01, .TimeStep = 1.0};

        const auto solidMask =
            Voxeliser::BuildSolidMask(TestBox::BuildTriangles(parameters), parameters);

        const auto problem = DiscreteProblem(parameters,
                                             materialProperties,
                                             boundaryConditions,
                                             solidMask,
                                             TestBox::BuildTriangles(parameters));

        const auto fixedTemperatureMask = problem.GetFixedTemperatureMask();
        const auto surfaceConductance = problem.GetSurfaceConductance();
        const auto heatCapacity = problem.BuildHeatCapacity();

        const auto steadyState = SystemMatrix(fixedTemperatureMask, solidMask, surfaceConductance);
        const auto transient = SystemMatrix(fixedTemperatureMask,
                                            solidMask,
                                            surfaceConductance,
                                            problem.BuildInverseFourierNumber());

        const auto& steadyStateDiagonal = steadyState.GetDiagonal();
        const auto& transientDiagonal = transient.GetDiagonal();

        SECTION("Transient diagonal is the steady-state diagonal plus the heat capacity")
        {
            for (Eigen::Index k = 0; k < 8; k++)
            {
                for (Eigen::Index j = 0; j < 8; j++)
                {
                    for (Eigen::Index i = 0; i < 8; i++)
                    {
                        if (fixedTemperatureMask(i, j, k))
                            continue;

                        REQUIRE(
                            transientDiagonal(i, j, k) ==
                            Catch::Approx(steadyStateDiagonal(i, j, k) + heatCapacity(i, j, k)));
                    }
                }
            }
        }

        SECTION("Fixed points keep a diagonal of one")
        {
            for (Eigen::Index k = 0; k < 8; k++)
            {
                for (Eigen::Index j = 0; j < 8; j++)
                {
                    for (Eigen::Index i = 0; i < 8; i++)
                    {
                        if (!fixedTemperatureMask(i, j, k))
                            continue;

                        REQUIRE(transientDiagonal(i, j, k) == 1.0);
                    }
                }
            }
        }
    }
}

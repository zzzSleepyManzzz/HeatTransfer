#include "TestBox.h"

namespace HeatTransfer::Tests
{
    std::vector<Core::Triangle>
    TestBox::BuildTriangles(const Core::SimulationParameters& parameters)
    {
        const double length = (parameters.Columns - 1) * parameters.GridSpacing;
        const double width = (parameters.Rows - 1) * parameters.GridSpacing;
        const double height = (parameters.Layers - 1) * parameters.GridSpacing;

        return {{{{{0, 0, 0}, {0, 0, height}, {0, width, height}}}}, // Left
                {{{{0, 0, 0}, {0, width, height}, {0, width, 0}}}},
                {{{{length, 0, 0}, {length, width, 0}, {length, width, height}}}}, // Right
                {{{{length, 0, 0}, {length, width, height}, {length, 0, height}}}},
                {{{{0, 0, 0}, {length, 0, 0}, {length, 0, height}}}}, // Other sides
                {{{{0, 0, 0}, {length, 0, height}, {0, 0, height}}}},
                {{{{0, width, 0}, {0, width, height}, {length, width, height}}}},
                {{{{0, width, 0}, {length, width, height}, {length, width, 0}}}},
                {{{{0, 0, 0}, {0, width, 0}, {length, width, 0}}}},
                {{{{0, 0, 0}, {length, width, 0}, {length, 0, 0}}}},
                {{{{0, 0, height}, {length, 0, height}, {length, width, height}}}},
                {{{{0, 0, height}, {length, width, height}, {0, width, height}}}}};
    }

    Core::BoundaryConditions
    TestBox::BuildBoundaryConditions(const Core::SurfaceCondition& left,
                                     const Core::SurfaceCondition& right,
                                     const Core::SurfaceCondition& otherSides)
    {
        return {.SurfaceIds = {0, 0, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2},
                .SurfaceConditions = {left, right, otherSides}};
    }

    std::shared_ptr<Solver::MultigridPreconditionedConjugateGradientSolver>
    TestBox::BuildSolver(const Core::SimulationParameters& parameters,
                         const Core::MaterialProperties& materialProperties,
                         const Core::BoundaryConditions& boundaryConditions,
                         const std::optional<Core::InitialConditions>& initialConditions)
    {
        return std::make_shared<Solver::MultigridPreconditionedConjugateGradientSolver>(
            parameters,
            materialProperties,
            boundaryConditions,
            initialConditions,
            BuildTriangles(parameters));
    }

    Core::Tensor3d
    TestBox::BuildTemperatureAlongLength(const Core::SimulationParameters& parameters,
                                         const std::function<double(double)>& temperatureAt)
    {
        auto temperature = Core::Tensor3d(parameters.Rows, parameters.Columns, parameters.Layers);

        for (int k = 0; k < parameters.Layers; k++)
        {
            for (int j = 0; j < parameters.Columns; j++)
            {
                for (int i = 0; i < parameters.Rows; i++)
                {
                    temperature(i, j, k) = temperatureAt(j * parameters.GridSpacing);
                }
            }
        }

        return temperature;
    }
}

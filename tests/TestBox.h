#pragma once

#include <vector>

#include "HeatTransfer/Core/BoundaryConditions.h"
#include "HeatTransfer/Core/SimulationParameters.h"
#include "HeatTransfer/Core/SurfaceCondition.h"
#include "HeatTransfer/Core/Triangle.h"

namespace HeatTransfer::Tests
{
    class TestBox
    {
    public:
        TestBox() = delete;

        static std::vector<Core::Triangle>
        BuildTriangles(const Core::SimulationParameters& parameters)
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

        static Core::BoundaryConditions
        BuildBoundaryConditions(const Core::SurfaceCondition& left,
                                const Core::SurfaceCondition& right,
                                const Core::SurfaceCondition& otherSides)
        {
            return {.SurfaceIds = {0, 0, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2},
                    .SurfaceConditions = {left, right, otherSides}};
        }
    };
}

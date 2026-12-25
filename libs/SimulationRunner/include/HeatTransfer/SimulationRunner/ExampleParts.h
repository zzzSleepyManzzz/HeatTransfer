#pragma once

#include <filesystem>
#include <vector>

#include "HeatTransfer/Core/BoundaryConditions.h"
#include "HeatTransfer/Core/Triangle.h"

#include "HeatTransfer/SimulationRunner/SimulationConfig.h"

namespace HeatTransfer::SimulationRunner
{
    class ExampleParts
    {
    public:
        ExampleParts() = delete;

        static std::vector<std::filesystem::path> FindPaths();
        static std::filesystem::path GetDefaultPath();
        static SimulationConfig CreateDefaultConfig();

    private:
        static constexpr const char* DEFAULT_PART = "heatsink_40x40x20.stl";
        static constexpr double METRES_PER_MILLIMETRE = 1e-3;
        static constexpr int CELLS_ALONG_LONGEST_SIDE = 100;

        static constexpr int BASE_SURFACE_ID = 0;
        static constexpr double BASE_TEMPERATURE = 350.0;

        static Core::BoundaryConditions
        BuildHotBase(const std::vector<Core::Triangle>& partGeometry);
    };
}

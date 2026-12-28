#pragma once

#include <filesystem>

#include "HeatTransfer/SimulationRunner/SimulationConfig.h"
#include "HeatTransfer/SimulationRunner/SimulationOutput.h"

namespace HeatTransfer::SimulationRunner
{
    class ResultExporter
    {
    public:
        ResultExporter() = delete;

        static void Export(const std::filesystem::path& path,
                           const SimulationConfig& config,
                           const SimulationOutput& output);
    };
}

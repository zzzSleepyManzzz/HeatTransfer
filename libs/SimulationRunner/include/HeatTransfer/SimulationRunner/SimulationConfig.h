#pragma once

#include <optional>
#include <vector>

#include "HeatTransfer/Core/BoundaryConditions.h"
#include "HeatTransfer/Core/InitialConditions.h"
#include "HeatTransfer/Core/MaterialProperties.h"
#include "HeatTransfer/Core/SimulationParameters.h"
#include "HeatTransfer/Core/Triangle.h"

namespace HeatTransfer::SimulationRunner
{
    struct SimulationConfig
    {
        HeatTransfer::Core::SimulationParameters Parameters;
        HeatTransfer::Core::MaterialProperties MaterialProperties;
        HeatTransfer::Core::BoundaryConditions BoundaryConditions;
        std::optional<HeatTransfer::Core::InitialConditions> InitialConditions;
        std::optional<std::vector<HeatTransfer::Core::Triangle>> PartGeometry;
    };
}
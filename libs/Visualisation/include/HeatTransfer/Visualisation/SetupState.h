#pragma once

#include <string>

#include "HeatTransfer/Core/BoundaryConditions.h"
#include "HeatTransfer/Core/InitialConditions.h"
#include "HeatTransfer/Core/MaterialProperties.h"
#include "HeatTransfer/Core/SimulationParameters.h"

#include "HeatTransfer/SimulationRunner/SimulationConfig.h"

namespace HeatTransfer::Visualisation
{
    struct SetupState
    {
        int Smoother = 3;               // Red-Black SOR by default
        int ResidualTrackingMetric = 0; // MAX by default
        int ErrorTrackingMetric = 0;    // MAX by default

        std::string PartPath;
        int PartUnits;
        int CellsAlongLongestSide;
        std::string PartError;
        bool PartChanged;

        std::string ExportPath;
        std::string ExportError;

        HeatTransfer::SimulationRunner::SimulationConfig SimulationConfig = {
            .Parameters = Core::SimulationParameters::Default(),
            .MaterialProperties = Core::MaterialProperties::Default()};

        Core::SimulationParameters TemporaryParameters = Core::SimulationParameters::Default();
        Core::MaterialProperties TemporaryMaterialProperties = Core::MaterialProperties::Default();
        Core::InitialConditions TemporaryInitialConditions = Core::InitialConditions::Default();
    };
}
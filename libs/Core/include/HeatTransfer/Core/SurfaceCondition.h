#pragma once

#include "HeatTransfer/Core/BoundaryType.h"

namespace HeatTransfer::Core
{
    struct SurfaceCondition
    {
        BoundaryType Type = BoundaryType::HEAT_FLUX;
        double Temperature = 300.0;            // FIXED_TEMPERATURE [K]
        double HeatFlux = 0.0;                 // HEAT_FLUX, into the part [W/m²]
        double HeatTransferCoefficient = 50.0; // CONVECTION [W/(m²·K)]
        double AmbientTemperature = 300.0;     // CONVECTION [K]

        bool operator==(const SurfaceCondition&) const = default;

        static SurfaceCondition Default();
        static SurfaceCondition FixedTemperature(double temperature);
        static SurfaceCondition HeatFluxIn(double heatFlux);
        static SurfaceCondition Insulated();
        static SurfaceCondition Convection(double heatTransferCoefficient,
                                           double ambientTemperature);
    };
}

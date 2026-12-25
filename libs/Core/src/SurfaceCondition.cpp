#include "HeatTransfer/Core/SurfaceCondition.h"

namespace HeatTransfer::Core
{
    SurfaceCondition SurfaceCondition::Default()
    {
        return Convection(50.0, 300.0);
    }

    SurfaceCondition SurfaceCondition::FixedTemperature(double temperature)
    {
        return {.Type = BoundaryType::FIXED_TEMPERATURE, .Temperature = temperature};
    }

    SurfaceCondition SurfaceCondition::HeatFluxIn(double heatFlux)
    {
        return {.Type = BoundaryType::HEAT_FLUX, .HeatFlux = heatFlux};
    }

    SurfaceCondition SurfaceCondition::Insulated()
    {
        return HeatFluxIn(0.0);
    }

    SurfaceCondition SurfaceCondition::Convection(double heatTransferCoefficient,
                                                  double ambientTemperature)
    {
        return {.Type = BoundaryType::CONVECTION,
                .HeatTransferCoefficient = heatTransferCoefficient,
                .AmbientTemperature = ambientTemperature};
    }
}

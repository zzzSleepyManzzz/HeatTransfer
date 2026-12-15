#pragma once

#include "HeatTransfer/Visualisation/PlotField.h"

namespace HeatTransfer::Visualisation
{
    struct SurfacePlotState
    {
        PlotField Field = PlotField::TEMPERATURE;

        bool ResetZoom = false;
        bool FitToSlice = false;  // Refit the axes to a new slice, keeping the rotation
        int SelectedColorMap = 9; // Jet by default

        bool HideLinesOn = false;
        bool RemoveFillOn = false;
    };
}

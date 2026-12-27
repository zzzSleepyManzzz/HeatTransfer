#pragma once

#include <implot3d.h>

#include "HeatTransfer/Visualisation/PlotSeries.h"

namespace HeatTransfer::Visualisation
{
    class PlotAxes
    {
    public:
        PlotAxes() = delete;

        static void
        SetupVolumeAxes(double xMax, double yMax, double zMax, double gridSpacing, bool resetZoom);
        static void SetupIterationAxisTicks(const PlotSeries& iterations);

    private:
        static void SetupLengthAxisTicks(ImAxis3D axis, double maxPoint, double gridSpacing);
        static double ComputeTickStep(double rawStep);
    };
}

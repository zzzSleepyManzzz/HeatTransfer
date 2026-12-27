#include "HeatTransfer/Visualisation/PlotAxes.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <string>
#include <vector>

#include <implot.h>

namespace HeatTransfer::Visualisation
{
    void PlotAxes::SetupVolumeAxes(
        double xMax, double yMax, double zMax, double gridSpacing, bool resetZoom)
    {
        const double longest = std::max({xMax, yMax, zMax});

        ImPlot3D::SetupAxes("Length [mm]", "Width [mm]", "Height [mm]");
        SetupLengthAxisTicks(ImAxis3D_X, xMax, gridSpacing);
        SetupLengthAxisTicks(ImAxis3D_Y, yMax, gridSpacing);
        SetupLengthAxisTicks(ImAxis3D_Z, zMax, gridSpacing);

        ImPlot3D::SetupAxesLimits(0.0, xMax, 0.0, yMax, 0.0, zMax, ImPlot3DCond_Always);
        ImPlot3D::SetupBoxRotation(
            30, -45, true, resetZoom ? ImPlot3DCond_Always : ImPlot3DCond_Once);

        ImPlot3D::SetupBoxScale(xMax / longest, yMax / longest, zMax / longest);
    }

    void PlotAxes::SetupLengthAxisTicks(ImAxis3D axis, double maxPoint, double gridSpacing)
    {
        // Ticks at round millimetre values on an axis whose coordinates are grid points

        const double lengthMm = maxPoint * gridSpacing * 1000.0;

        if (lengthMm <= 0.0)
            return;

        // About 5 ticks with a step of 1, 2 or 5 times a power of ten
        const double step = ComputeTickStep(lengthMm / 5.0);

        std::vector<double> positions;
        std::vector<std::string> labels;

        for (double tickMm = 0.0; tickMm <= lengthMm + 1e-9 * lengthMm; tickMm += step)
        {
            positions.push_back(tickMm / (gridSpacing * 1000.0));
            labels.push_back(std::format("{:g}", tickMm));
        }

        std::vector<const char*> labelPointers;

        for (const auto& label : labels)
            labelPointers.push_back(label.c_str());

        ImPlot3D::SetupAxisTicks(
            axis, positions.data(), (int)positions.size(), labelPointers.data());
    }

    double PlotAxes::ComputeTickStep(double rawStep)
    {
        const double magnitude = std::pow(10.0, std::floor(std::log10(rawStep)));
        const double normalised = rawStep / magnitude;

        return (normalised < 1.5   ? 1.0
                : normalised < 3.5 ? 2.0
                : normalised < 7.5 ? 5.0
                                   : 10.0) *
               magnitude;
    }

    void PlotAxes::SetupIterationAxisTicks(const PlotSeries& iterations)
    {
        const double step =
            ComputeTickStep(std::max(1.0, (iterations.Max - iterations.Min) / 10.0));

        std::vector<double> positions;

        for (double tick = std::ceil(iterations.Min / step) * step; tick <= iterations.Max;
             tick += step)
        {
            positions.push_back(tick);
        }

        ImPlot::SetupAxisTicks(ImAxis_X1, positions.data(), (int)positions.size());
    }
}

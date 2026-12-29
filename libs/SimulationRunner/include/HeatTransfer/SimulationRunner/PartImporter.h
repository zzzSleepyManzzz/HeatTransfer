#pragma once

#include <filesystem>
#include <vector>

#include "HeatTransfer/Core/SimulationParameters.h"
#include "HeatTransfer/Core/Triangle.h"

namespace HeatTransfer::SimulationRunner
{
    class PartImporter
    {
    public:
        PartImporter() = delete;

        static std::vector<Core::Triangle> Import(const std::filesystem::path& path,
                                                  double metresPerUnit);

        static Core::SimulationParameters
        FitGridToPart(const std::vector<Core::Triangle>& partGeometry,
                      int cellsAlongLongestSide,
                      Core::SimulationParameters parameters);

    private:
        static constexpr int MIN_POINTS = 4;

        static int CountPoints(double length, double gridSpacing);
    };
}

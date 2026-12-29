#pragma once

#include <memory>

#include "HeatTransfer/Core/ErrorMetric.h"
#include "HeatTransfer/Core/ResidualMetric.h"

#include "HeatTransfer/SimulationRunner/SimulationOutput.h"

namespace HeatTransfer::Visualisation
{
    class StatisticsData
    {
    public:
        StatisticsData(std::shared_ptr<HeatTransfer::SimulationRunner::SimulationOutput> output,
                       double durationInSeconds);

        double GetDurationInSeconds() const;

        double GetMaxTemperature() const;
        double GetMinTemperature() const;
        double GetMeanTemperature() const;

        const Core::ErrorMetric& GetFinalError() const;
        const Core::ResidualMetric& GetFinalResidual() const;
        int GetTotalIterations() const;

        bool IsConverged() const;

    private:
        double _durationInSeconds;

        double _maxTemperature;
        double _minTemperature;
        double _meanTemperature;

        Core::ErrorMetric _finalError;
        Core::ResidualMetric _finalResidual;
        int _totalIterations;

        bool _isConverged;
    };
}
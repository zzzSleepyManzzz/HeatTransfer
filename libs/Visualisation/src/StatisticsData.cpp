#include "HeatTransfer/Visualisation/StatisticsData.h"

#include <stdexcept>

#include "HeatTransfer/Core/Tensor3dStatistics.h"

namespace HeatTransfer::Visualisation
{
    StatisticsData::StatisticsData(
        std::shared_ptr<HeatTransfer::SimulationRunner::SimulationOutput> output,
        double durationInSeconds)
        : _durationInSeconds(durationInSeconds)
    {
        const auto& temperature = *output->TemperatureTensor;
        const auto& pointMask = *output->PointMask;

        _minTemperature = Core::Tensor3dStatistics::Min(temperature, pointMask);
        _maxTemperature = Core::Tensor3dStatistics::Max(temperature, pointMask);
        _meanTemperature = Core::Tensor3dStatistics::Mean(temperature, pointMask);

        const auto& errorMetrics = output->ErrorMetrics;
        const auto& residualMetrics = output->ResidualMetrics;

        if (errorMetrics.empty() || residualMetrics.empty())
        {
            throw std::runtime_error("Simulation output has no metrics");
        }

        _finalError = *errorMetrics.back();
        _finalResidual = *residualMetrics.back();
        _totalIterations = (int)errorMetrics.size();

        _isConverged = output->IsConverged;
    }

    double StatisticsData::GetDurationInSeconds()
    {
        return _durationInSeconds;
    }

    double StatisticsData::GetMaxTemperature()
    {
        return _maxTemperature;
    }

    double StatisticsData::GetMinTemperature()
    {
        return _minTemperature;
    }

    double StatisticsData::GetMeanTemperature()
    {
        return _meanTemperature;
    }

    const Core::ErrorMetric& StatisticsData::GetFinalError()
    {
        return _finalError;
    }

    const Core::ResidualMetric& StatisticsData::GetFinalResidual()
    {
        return _finalResidual;
    }

    int StatisticsData::GetTotalIterations()
    {
        return _totalIterations;
    }

    bool StatisticsData::IsConverged()
    {
        return _isConverged;
    }
}
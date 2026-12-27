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

    double StatisticsData::GetDurationInSeconds() const
    {
        return _durationInSeconds;
    }

    double StatisticsData::GetMaxTemperature() const
    {
        return _maxTemperature;
    }

    double StatisticsData::GetMinTemperature() const
    {
        return _minTemperature;
    }

    double StatisticsData::GetMeanTemperature() const
    {
        return _meanTemperature;
    }

    const Core::ErrorMetric& StatisticsData::GetFinalError() const
    {
        return _finalError;
    }

    const Core::ResidualMetric& StatisticsData::GetFinalResidual() const
    {
        return _finalResidual;
    }

    int StatisticsData::GetTotalIterations() const
    {
        return _totalIterations;
    }

    bool StatisticsData::IsConverged() const
    {
        return _isConverged;
    }
}
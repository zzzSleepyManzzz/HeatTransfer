#include "HeatTransfer/Visualisation/RenderFrameData.h"

#include <algorithm>
#include <limits>
#include <stdexcept>

#include <tracy/Tracy.hpp>

#include "HeatTransfer/Core/Tensor3dMapper.h"
#include "HeatTransfer/Core/Tensor3dSampler.h"
#include "HeatTransfer/Core/Tensor3dStatistics.h"

namespace HeatTransfer::Visualisation
{
    RenderFrameData::RenderFrameData(
        std::shared_ptr<HeatTransfer::SimulationRunner::SimulationOutput> output)
        : _temperature(output->TemperatureTensor)
        , _residual(output->ResidualTensor)
        , _temperatureSnapshots(output->TemperatureSnapshots)
        , _residualSnapshots(output->ResidualSnapshots)
        , _pointMask(output->PointMask)
        , _hasEmptyCells(Core::Tensor3dMapper::AsVector(*output->SolidMask).minCoeff() == 0.0)
        , _snapshotStride(output->SnapshotStride)
        , _snapshotPointMask(std::make_shared<Core::Tensor3d>(
              Core::Tensor3dSampler::Downsample(*_pointMask, _snapshotStride)))
        , _dimensions(output->TemperatureTensor->dimensions())
        , _timeStep(GetNumberOfTimeSteps())
    {
        ComputeFieldRanges();

        _residual = std::make_shared<Core::Tensor3d>(ToLogScale(*_residual));

        if (!_temperatureSnapshots.empty())
            PopulateTimeStepFields();

        PopulateConvergenceSeries(*output);
    }

    void RenderFrameData::ComputeFieldRanges()
    {
        _temperatureMin = Core::Tensor3dStatistics::Min(*_temperature, *_pointMask);
        _temperatureMax = Core::Tensor3dStatistics::Max(*_temperature, *_pointMask);

        _residualMax = Core::Tensor3dStatistics::Max(*_residual, *_pointMask);

        for (std::size_t i = 0; i < _temperatureSnapshots.size(); i++)
        {
            const auto& temperature = *_temperatureSnapshots[i];
            const auto& residual = *_residualSnapshots[i];

            _temperatureMin = std::min(
                _temperatureMin, Core::Tensor3dStatistics::Min(temperature, *_snapshotPointMask));
            _temperatureMax = std::max(
                _temperatureMax, Core::Tensor3dStatistics::Max(temperature, *_snapshotPointMask));

            _residualMax = std::max(_residualMax,
                                    Core::Tensor3dStatistics::Max(residual, *_snapshotPointMask));
        }

        _residualMax = std::log10(std::max(_residualMax, std::numeric_limits<double>::min()));
        _residualMin = _residualMax - RESIDUAL_LOG_DECADES;
    }

    Core::Tensor3d RenderFrameData::ToLogScale(Core::Tensor3d residual) const
    {
        auto values = Core::Tensor3dMapper::AsVector(residual);
        values = values.array().max(std::pow(10.0, _residualMin)).log10();

        return residual;
    }

    void RenderFrameData::PopulateTimeStepFields()
    {
        // Populate temperature and residual tensors for the last time step

        _temperature = std::make_shared<Core::Tensor3d>(_dimensions);
        _residual = std::make_shared<Core::Tensor3d>(_dimensions);

        SetTimeStep(GetNumberOfTimeSteps());
    }

    void RenderFrameData::PopulateConvergenceSeries(
        const HeatTransfer::SimulationRunner::SimulationOutput& output)
    {
        for (auto errorMetric : output.ErrorMetrics)
        {
            _iterations.Values.push_back((double)_iterations.Values.size() + 1.0);
            _maxErrors.Values.push_back(errorMetric->ErrorMax);
            _meanErrors.Values.push_back(errorMetric->ErrorMean);
            _rmsErrors.Values.push_back(errorMetric->ErrorRMS);
        }

        for (auto residualMetric : output.ResidualMetrics)
        {
            _maxResiduals.Values.push_back(residualMetric->ResidualMax);
            _meanResiduals.Values.push_back(residualMetric->ResidualMean);
            _rmsResiduals.Values.push_back(residualMetric->ResidualRMS);
        }

        ComputeRange(_iterations);

        ComputeRange(_maxErrors);
        ComputeRange(_meanErrors);
        ComputeRange(_rmsErrors);

        ComputeRange(_maxResiduals);
        ComputeRange(_meanResiduals);
        ComputeRange(_rmsResiduals);
    }

    void RenderFrameData::ComputeRange(PlotSeries& series)
    {
        if (series.Values.empty())
            return;

        const auto [min, max] = std::minmax_element(series.Values.begin(), series.Values.end());

        series.Min = *min;
        series.Max = *max;
    }

    const Core::Tensor3d& RenderFrameData::GetField(PlotField field) const
    {
        return field == PlotField::RESIDUAL ? *_residual : *_temperature;
    }

    double RenderFrameData::GetFieldMin(PlotField field) const
    {
        return field == PlotField::RESIDUAL ? _residualMin : _temperatureMin;
    }

    double RenderFrameData::GetFieldMax(PlotField field) const
    {
        return field == PlotField::RESIDUAL ? _residualMax : _temperatureMax;
    }

    const Core::Tensor3d& RenderFrameData::GetPointMask() const
    {
        return *_pointMask;
    }

    int RenderFrameData::GetTimeStep() const
    {
        return _timeStep;
    }

    int RenderFrameData::GetNumberOfTimeSteps() const
    {
        return std::max(0, (int)_temperatureSnapshots.size() - 1);
    }

    void RenderFrameData::SetTimeStep(int timeStep)
    {
        ZoneScoped;

        _timeStep = std::clamp(timeStep, 0, GetNumberOfTimeSteps());

        *_temperature = UpsampleSnapshot(*_temperatureSnapshots[_timeStep]);
        *_residual = ToLogScale(UpsampleSnapshot(*_residualSnapshots[_timeStep]));
    }

    Core::Tensor3d RenderFrameData::UpsampleSnapshot(const Core::Tensor3d& snapshot)
    {
        auto upsampled = Core::Tensor3dSampler::Upsample(snapshot, _snapshotStride, _dimensions);

        if (!_hasEmptyCells)
            return upsampled;

        const Core::Tensor3d partSnapshot = snapshot * *_snapshotPointMask;

        const auto upsampledPart =
            Core::Tensor3dSampler::Upsample(partSnapshot, _snapshotStride, _dimensions);
        const auto upsampledPointMask =
            Core::Tensor3dSampler::Upsample(*_snapshotPointMask, _snapshotStride, _dimensions);

        return (upsampledPointMask > 0.0).select(upsampledPart / upsampledPointMask, upsampled);
    }

    const PlotSeries& RenderFrameData::GetIterations() const
    {
        return _iterations;
    }

    const PlotSeries& RenderFrameData::GetConvergence(ConvergenceMetric metric,
                                                      Core::TrackingMetric statistic) const
    {
        const bool isResidual = metric == ConvergenceMetric::RESIDUAL;

        switch (statistic)
        {
            case Core::TrackingMetric::MAX:
                return isResidual ? _maxResiduals : _maxErrors;
            case Core::TrackingMetric::MEAN:
                return isResidual ? _meanResiduals : _meanErrors;
            case Core::TrackingMetric::RMS:
                return isResidual ? _rmsResiduals : _rmsErrors;
            default:
                throw std::runtime_error("Invalid tracking metric");
        }
    }
}

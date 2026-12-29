#include "HeatTransfer/Visualisation/RendererModel.h"

namespace HeatTransfer::Visualisation
{
    RendererModel::RendererModel(
        std::shared_ptr<HeatTransfer::SimulationRunner::SimulationConfig> config,
        std::shared_ptr<HeatTransfer::SimulationRunner::SimulationOutput> output,
        double durationInSeconds)
        : _simulationConfig(config)
        , _simulationOutput(output)
        , _renderFrameData(std::make_shared<RenderFrameData>(output))
        , _statisticsData(std::make_shared<StatisticsData>(output, durationInSeconds))
        , _needsSimulationUpdate(false)
    {
    }

    std::shared_ptr<const HeatTransfer::SimulationRunner::SimulationConfig>
    RendererModel::GetSimulationConfig() const
    {
        return _simulationConfig;
    }

    std::shared_ptr<const HeatTransfer::SimulationRunner::SimulationOutput>
    RendererModel::GetSimulationOutput() const
    {
        return _simulationOutput;
    }

    std::shared_ptr<RenderFrameData> RendererModel::GetRenderFrameData() const
    {
        return _renderFrameData;
    }

    std::shared_ptr<StatisticsData> RendererModel::GetStatisticsData() const
    {
        return _statisticsData;
    }

    void RendererModel::UpdateModel(
        std::shared_ptr<HeatTransfer::SimulationRunner::SimulationConfig> config)
    {
        _pendingSimulationConfig = config;
        _needsSimulationUpdate = true;
    }

    std::shared_ptr<HeatTransfer::SimulationRunner::SimulationConfig>
    RendererModel::GetPendingSimulationConfig() const
    {
        return _pendingSimulationConfig;
    }

    bool RendererModel::NeedsSimulationUpdate() const
    {
        return _needsSimulationUpdate;
    }

    void RendererModel::ClearSimulationUpdate()
    {
        _needsSimulationUpdate = false;
    }

    void RendererModel::CancelSimulation()
    {
        _needsSimulationCancel = true;
    }

    bool RendererModel::NeedsSimulationCancel() const
    {
        return _needsSimulationCancel;
    }

    void RendererModel::ClearSimulationCancel()
    {
        _needsSimulationCancel = false;
    }

    void
    RendererModel::SetSimulationProgress(bool isRunning, int currentIteration, int currentTimeStep)
    {
        _isSimulationRunning = isRunning;
        _currentIteration = currentIteration;
        _currentTimeStep = currentTimeStep;
    }

    bool RendererModel::IsSimulationRunning() const
    {
        return _isSimulationRunning;
    }

    int RendererModel::GetCurrentIteration() const
    {
        return _currentIteration;
    }

    int RendererModel::GetCurrentTimeStep() const
    {
        return _currentTimeStep;
    }
}
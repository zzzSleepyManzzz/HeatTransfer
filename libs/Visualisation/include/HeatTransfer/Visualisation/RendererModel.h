#pragma once

#include <memory>

#include "HeatTransfer/SimulationRunner/SimulationConfig.h"
#include "HeatTransfer/SimulationRunner/SimulationOutput.h"

#include "HeatTransfer/Visualisation/RenderFrameData.h"
#include "HeatTransfer/Visualisation/StatisticsData.h"

namespace HeatTransfer::Visualisation
{
    class RendererModel
    {
    public:
        RendererModel(std::shared_ptr<HeatTransfer::SimulationRunner::SimulationConfig> config,
                      std::shared_ptr<HeatTransfer::SimulationRunner::SimulationOutput> output,
                      double durationInSeconds);

        std::shared_ptr<const HeatTransfer::SimulationRunner::SimulationConfig>
        GetSimulationConfig() const;
        std::shared_ptr<const HeatTransfer::SimulationRunner::SimulationOutput>
        GetSimulationOutput() const;
        std::shared_ptr<RenderFrameData> GetRenderFrameData() const;
        std::shared_ptr<StatisticsData> GetStatisticsData() const;

        void UpdateModel(std::shared_ptr<HeatTransfer::SimulationRunner::SimulationConfig> config);
        std::shared_ptr<HeatTransfer::SimulationRunner::SimulationConfig>
        GetPendingSimulationConfig() const;
        bool NeedsSimulationUpdate() const;
        void ClearSimulationUpdate();

        void CancelSimulation();
        bool NeedsSimulationCancel() const;
        void ClearSimulationCancel();

        void SetSimulationProgress(bool isRunning, int currentIteration, int currentTimeStep);
        bool IsSimulationRunning() const;
        int GetCurrentIteration() const;
        int GetCurrentTimeStep() const;

    private:
        std::shared_ptr<HeatTransfer::SimulationRunner::SimulationConfig> _simulationConfig;
        std::shared_ptr<HeatTransfer::SimulationRunner::SimulationConfig> _pendingSimulationConfig;
        std::shared_ptr<HeatTransfer::SimulationRunner::SimulationOutput> _simulationOutput;
        std::shared_ptr<RenderFrameData> _renderFrameData;
        std::shared_ptr<StatisticsData> _statisticsData;

        bool _needsSimulationUpdate;
        bool _needsSimulationCancel = false;

        bool _isSimulationRunning = false;
        int _currentIteration = 0;
        int _currentTimeStep = 0;
    };
}
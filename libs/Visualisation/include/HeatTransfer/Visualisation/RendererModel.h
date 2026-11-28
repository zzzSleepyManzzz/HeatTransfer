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
        GetSimulationConfig();
        std::shared_ptr<RenderFrameData> GetRenderFrameData();
        std::shared_ptr<StatisticsData> GetStatisticsData();

        void UpdateModel(std::shared_ptr<HeatTransfer::SimulationRunner::SimulationConfig> config);
        std::shared_ptr<HeatTransfer::SimulationRunner::SimulationConfig>
        GetPendingSimulationConfig();
        bool NeedsSimulationUpdate();
        void ClearSimulationUpdate();

        void CancelSimulation();
        bool NeedsSimulationCancel();
        void ClearSimulationCancel();

        void SetSimulationProgress(bool isRunning, int currentIteration, int currentTimeStep);
        bool IsSimulationRunning();
        int GetCurrentIteration();
        int GetCurrentTimeStep();

    private:
        std::shared_ptr<HeatTransfer::SimulationRunner::SimulationConfig> _simulationConfig;
        std::shared_ptr<HeatTransfer::SimulationRunner::SimulationConfig> _pendingSimulationConfig;
        std::shared_ptr<RenderFrameData> _renderFrameData;
        std::shared_ptr<StatisticsData> _statisticsData;

        bool _needsSimulationUpdate;
        bool _needsSimulationCancel = false;

        bool _isSimulationRunning = false;
        int _currentIteration = 0;
        int _currentTimeStep = 0;
    };
}
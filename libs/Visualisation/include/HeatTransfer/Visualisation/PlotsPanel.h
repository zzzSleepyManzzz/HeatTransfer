#pragma once

#include <vector>

#include "HeatTransfer/Visualisation/ConvergencePlotsState.h"
#include "HeatTransfer/Visualisation/IPanel.h"
#include "HeatTransfer/Visualisation/PartData.h"
#include "HeatTransfer/Visualisation/PartTab.h"
#include "HeatTransfer/Visualisation/SetupState.h"
#include "HeatTransfer/Visualisation/VolumeMeshCache.h"
#include "HeatTransfer/Visualisation/VolumeViewState.h"

namespace HeatTransfer::Visualisation
{
    class PlotsPanel : public IPanel
    {
    public:
        PlotsPanel(std::shared_ptr<ConsoleLogger> logger, std::shared_ptr<SetupState> setupState);
        void Render(std::shared_ptr<RendererModel> model) override;

    private:
        static constexpr const char* COLOR_MAP_OPTIONS[16] = {
            "Deep",
            "Dark",
            "Pastel",
            "Paired",
            "Viridis",
            "Plasma",
            "Hot",
            "Cool",
            "Pink",
            "Jet",
            "Twilight",
            "RdBu",
            "BrBG",
            "PiYG",
            "Spectral",
            "Greys",
        };

        static constexpr const char* CONVERGENCE_METRIC_OPTIONS[2] = {"Error", "Residual"};

        static constexpr ImVec4 TOLERANCE_COLOUR = {0.8f, 0.8f, 0.8f, 1.0f};
        static constexpr double LOG_AXIS_MARGIN = 2.0;

        static constexpr const char* PLANE_LABELS[3] = {"X slice", "Y slice", "Z slice"};
        static constexpr float TIME_STEP_SLIDER_WIDTH_EMS = 16.0f;
        static constexpr double SHARP_EDGE_ANGLE_DEGREES = 30.0;

        std::shared_ptr<RenderFrameData> _shownRenderFrameData;
        std::shared_ptr<const SimulationRunner::SimulationConfig> _shownSimulationConfig;
        std::shared_ptr<PartData> _shownPartData;

        std::shared_ptr<SetupState> _setupState;
        std::shared_ptr<PartTab> _partTab;

        std::shared_ptr<VolumeViewState> _volumeViewState;
        std::shared_ptr<VolumeMeshCache> _temperatureVolumeMeshCache;
        std::shared_ptr<VolumeMeshCache> _residualVolumeMeshCache;

        std::shared_ptr<ConvergencePlotsState> _convergencePlotsState;

        void ResetViewsIfNeeded();
        void ResetViewsIfRequested();
        void ShowPlotsWindow();
        void CreatePlotTabs();
        void CreateVolumeView(PlotField field);
        void CreateDisplayControls(int& colorMap);
        void CreateSliceControls(PlotField field);
        void CreateSliceControl(PlotField field, int axis);
        void CreateTimeStepSlider();
        void CreateVolumePlot(PlotField field, VolumeMeshCache& meshCache, int colorMap);
        void PlotVolumeMeshes(VolumeMeshCache& meshCache);
        void CreateColourBar(PlotField field, int colorMap);
        void CreateConvergencePlots(ConvergencePlotsState& state);
        static void CreateMetricCombo(ConvergencePlotsState& state);
        void PrintConvergenceHistory(ConvergenceMetric metric);
        void CreateConvergencePlot(const ConvergencePlotsState& state);
        static void PlotConvergenceLine(const char* label,
                                        const PlotSeries& iterations,
                                        const PlotSeries& series);
        static void PlotToleranceLine(double tolerance);
    };
}
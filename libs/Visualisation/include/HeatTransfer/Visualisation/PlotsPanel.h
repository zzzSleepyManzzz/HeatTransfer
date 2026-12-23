#pragma once

#include <string>
#include <vector>

#include "HeatTransfer/Visualisation/ConvergencePlotsState.h"
#include "HeatTransfer/Visualisation/IPanel.h"
#include "HeatTransfer/Visualisation/PartTab.h"
#include "HeatTransfer/Visualisation/SetupState.h"
#include "HeatTransfer/Visualisation/SliceData.h"
#include "HeatTransfer/Visualisation/SliceState.h"
#include "HeatTransfer/Visualisation/SurfacePlotState.h"
#include "HeatTransfer/Visualisation/VolumeMeshCache.h"
#include "HeatTransfer/Visualisation/VolumeViewState.h"

namespace HeatTransfer::Visualisation
{
    class PlotsPanel : public IPanel
    {
    public:
        PlotsPanel(std::shared_ptr<ConsoleLogger> logger, std::shared_ptr<SetupState> setupState);
        void Render(std::shared_ptr<RendererModel> model) override;

        static void
        SetupVolumeAxes(double xMax, double yMax, double zMax, double gridSpacing, bool resetZoom);
        static void PlotMesh(const char* label, VolumeMesh& mesh, bool showLines);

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

        static constexpr const char* AXIS_OPTIONS[3] = {"X (length)", "Y (width)", "Z (height)"};

        static constexpr const char* PLANE_LABELS[3] = {"X slice", "Y slice", "Z slice"};

        static constexpr const char* FACE_LABELS[6] = {
            "##Left", "##Right", "##Top", "##Bottom", "##Front", "##Back"};

        static constexpr int SLICE_PLOT_POINTS = 10000;

        std::shared_ptr<RenderFrameData> _shownRenderFrameData;
        std::shared_ptr<const SimulationRunner::SimulationConfig> _shownSimulationConfig;

        std::shared_ptr<SetupState> _setupState;
        std::shared_ptr<PartTab> _partTab;

        std::shared_ptr<VolumeViewState> _volumeViewState;
        std::shared_ptr<VolumeMeshCache> _temperatureVolumeMeshCache;
        std::shared_ptr<VolumeMeshCache> _residualVolumeMeshCache;

        std::shared_ptr<SurfacePlotState> _temperatureSurfacePlotState;
        std::shared_ptr<SurfacePlotState> _residualSurfacePlotState;
        std::shared_ptr<SliceState> _sliceState;

        std::shared_ptr<ConvergencePlotsState> _errorConvergencePlotsState;
        std::shared_ptr<ConvergencePlotsState> _residualConvergencePlotsState;

        void ResetViewsIfNeeded();
        void ShowPlotsWindow();
        void CreateVolumeView(PlotField field);
        void CreateTimeStepSlider();
        static void SetupLengthAxisTicks(ImAxis3D axis, double maxPoint, double gridSpacing);
        double GetGridSpacing();
        void CreateSurfacePlot(SurfacePlotState& state);
        SliceData CreateSliceSelector(const Core::Tensor3d& field, const Core::Tensor3d& pointMask);
        void CreateConvergencePlots(ConvergencePlotsState& state);
        void CreateConvergencePlot(const ConvergencePlotsState& state,
                                   Core::TrackingMetric statistic,
                                   const std::string& statisticLabel);
    };
}
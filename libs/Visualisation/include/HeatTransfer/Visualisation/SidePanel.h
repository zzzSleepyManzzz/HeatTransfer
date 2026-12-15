#pragma once

#include <algorithm>

#include "HeatTransfer/Core/Faces.h"
#include "HeatTransfer/Core/Smoother.h"
#include "HeatTransfer/Core/TrackingMetric.h"

#include "HeatTransfer/Visualisation/IPanel.h"
#include "HeatTransfer/Visualisation/SettingsState.h"

namespace HeatTransfer::Visualisation
{
    class SidePanel : public IPanel
    {
    public:
        SidePanel(std::shared_ptr<ConsoleLogger> logger);
        void Render(std::shared_ptr<RendererModel> model) override;

    private:
        static constexpr const char* ANALYSIS_TYPE_OPTIONS[2] = {"Steady-state", "Transient"};

        static constexpr const char* SMOOTHER_OPTIONS[4] = {
            "Jacobi", "Gauss-Seidel", "Successive over relaxation", "Red-Black SOR"};

        static constexpr const HeatTransfer::Core::Smoother SMOOTHER_ARRAY[4] = {
            HeatTransfer::Core::Smoother::JACOBI,
            HeatTransfer::Core::Smoother::GAUSS_SEIDEL,
            HeatTransfer::Core::Smoother::SUCCESSIVE_OVER_RELAXATION,
            HeatTransfer::Core::Smoother::RED_BLACK_SOR};

        static constexpr const char* TRACKER_OPTIONS[3] = {"Max", "Mean", "RMS"};

        static constexpr const HeatTransfer::Core::TrackingMetric TRACKER_ARRAY[3] = {
            HeatTransfer::Core::TrackingMetric::MAX,
            HeatTransfer::Core::TrackingMetric::MEAN,
            HeatTransfer::Core::TrackingMetric::RMS};

        static constexpr const char* FACE_NAMES[6] = {
            "Left face", "Right face", "Top face", "Bottom face", "Front face", "Back face"};

        static constexpr const char* BOUNDARY_TYPE_OPTIONS[3] = {
            "Fixed temperature", "Heat flux", "Convection"};

        static constexpr const char* LETTER_NAMES[2] = {"H", "T"};

        static constexpr const char* UNIT_OPTIONS[3] = {"Millimetres", "Inches", "Metres"};

        static constexpr double METRES_PER_UNIT[3] = {1e-3, 0.0254, 1.0};

        static constexpr long long MAX_GRID_POINTS = 20'000'000;

        std::shared_ptr<SettingsState> _settingsState;

        void ShowSideBar();

        void AddProgress();
        void AddSetup();
        void AddPartGeometryButton();
        bool ImportPart();
        void AddParametersButton();
        void AddMaterialPropertiesButton();
        void AddBoundaryConditionsButton();
        void AddInitialConditionsButton();
        void AddRunButton();

        void AddStatistics();
    };
}
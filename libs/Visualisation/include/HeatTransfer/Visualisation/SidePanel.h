#pragma once

#include <algorithm>
#include <string>
#include <vector>

#include "HeatTransfer/Core/Smoother.h"
#include "HeatTransfer/Core/TrackingMetric.h"

#include "HeatTransfer/Visualisation/IPanel.h"
#include "HeatTransfer/Visualisation/SetupState.h"

namespace HeatTransfer::Visualisation
{
    class SidePanel : public IPanel
    {
    public:
        SidePanel(std::shared_ptr<ConsoleLogger> logger, std::shared_ptr<SetupState> setupState);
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

        static constexpr const char* UNIT_OPTIONS[3] = {"Millimetres", "Inches", "Metres"};

        static constexpr double METRES_PER_UNIT[3] = {1e-3, 0.0254, 1.0};

        static constexpr long long MAX_GRID_POINTS = 20'000'000;

        static constexpr ImVec4 ERROR_COLOUR = {1.0f, 0.4f, 0.4f, 1.0f};
        static constexpr ImVec4 LABEL_COLOUR = {0.62f, 0.64f, 0.67f, 1.0f};
        static constexpr ImVec4 RUNNING_COLOUR = {0.35f, 0.58f, 0.9f, 1.0f};
        static constexpr ImVec4 CONVERGED_COLOUR = {0.37f, 0.72f, 0.47f, 1.0f};
        static constexpr ImVec4 NOT_CONVERGED_COLOUR = {0.9f, 0.55f, 0.25f, 1.0f};

        std::shared_ptr<SetupState> _setupState;

        void ShowSideBar();

        void AddSetup();
        void AddAnalysisTypeComboBox();
        void AddImportPartButton();
        static void SetupPopupWindow();
        static void AddPopupHeader(const char* firstLine, const char* secondLine);
        void AddExamplePartCombo();
        void AddImportPartInputs();
        static bool AddPathInputWithBrowseButton(const char* label, std::string& path);
        void BrowseForPart();
        void AddLoadedPartSummary();
        void AddImportPartPopupButtons();
        static bool AddOkButton();
        static bool AddCancelButton();
        bool ImportPart();
        void UpdatePart(const std::vector<Core::Triangle>& partGeometry,
                        const Core::SimulationParameters& parameters);
        void LogImportedPart();
        void AddParametersButton();
        void AddSolverParameterInputs();
        void AddSolverOptionCombos();
        void AddTransientParameterInputs();
        void AddParametersPopupButtons();
        void ResetTemporaryParameters();
        void AddMaterialPropertiesButton();
        void AddMaterialPropertyInputs();
        void AddMaterialPropertiesPopupButtons();
        void AddRunButton();
        void StartSimulation();
        void AddExportResultsButton();
        void AddExportPathInput();
        void BrowseForExportPath();
        void AddExportResultsPopupButtons();
        bool ExportResults();

        void AddSummary();
        void AddRunStatus(const StatisticsData& statisticsData);
        static void
        AddStatusLine(const ImVec4& colour, const char* status, const std::string& detail);
        void AddRunSummary(const StatisticsData& statisticsData);
        static void AddSummaryRow(const char* label, const std::string& value);
        static void AddRightAlignedText(const std::string& text);
        static void AddTemperatureSummary(const StatisticsData& statisticsData);
        static void AddFinalIterationSummary(const StatisticsData& statisticsData);
        static void AddFinalIterationHeader();
        static void AddFinalIterationRow(const char* label, double error, double residual);
    };
}
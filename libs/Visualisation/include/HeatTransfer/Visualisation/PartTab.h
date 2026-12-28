#pragma once

#include <memory>
#include <optional>
#include <string>

#include "HeatTransfer/Visualisation/ConsoleLogger.h"
#include "HeatTransfer/Visualisation/PartConditions.h"
#include "HeatTransfer/Visualisation/PartData.h"
#include "HeatTransfer/Visualisation/PartViewState.h"
#include "HeatTransfer/Visualisation/SetupState.h"
#include "HeatTransfer/Visualisation/VolumeMesh.h"

namespace HeatTransfer::Visualisation
{
    class PartTab
    {
    public:
        PartTab(std::shared_ptr<ConsoleLogger> logger, std::shared_ptr<SetupState> setupState);
        void UpdatePartData();
        void Render();
        void ResetView();

    private:
        static constexpr float PART_VIEW_WIDTH = 0.7f;
        static constexpr float SURFACE_TABLE_HEIGHT = 0.35f;

        static constexpr ImVec4 SURFACE_COLOUR = {0.66f, 0.68f, 0.71f, 1.0f};
        static constexpr ImVec4 SELECTED_COLOUR = {1.0f, 0.82f, 0.25f, 1.0f};

        std::shared_ptr<ConsoleLogger> _logger;
        std::shared_ptr<SetupState> _setupState;
        std::shared_ptr<PartViewState> _state;
        std::shared_ptr<PartData> _partData;
        std::shared_ptr<PartConditions> _partConditions;

        void StartNewPart();
        void SplitPart();
        void ResetPartConditions();
        void UpdateBoundaryConditions();

        void CreateToolbar();
        void CreateSplitAngleSlider();
        void ChangeSplitAngle();

        void CreatePartView();
        void SetupAxes();
        void PlotSurfaces();
        std::vector<ImU32> BuildTriangleColours() const;
        ImVec4 GetSurfaceColour(int surfaceId) const;
        void HandleMouse();
        std::optional<int> FindSurfaceUnderMouse() const;
        void ShowSurfaceTooltip(int surfaceId) const;
        void SelectSurface(const std::optional<int>& surfaceId);
        void ToggleSelection(int surfaceId);
        void StartEditing(int surfaceId);

        void CreateConditionsPanel();
        void CreateSurfaceTable();
        std::vector<int> GetSurfaceIdsSetFirst() const;
        static void SetupSurfaceColumns();
        void CreateSurfaceRows(const std::vector<int>& surfaceIds);
        void CreateSurfaceRow(int surfaceId);
        void CreateColourSquare(int surfaceId) const;
        void CreateSurfaceName(int surfaceId);
        void EditSelectedSurfaces();
        void ShowSelectionSummary() const;
        double ComputeSelectedArea() const;
        void EditSelectedCondition();
        void CreateSelectionButtons();
        static bool CreateApplyButton();
        void ApplyToSelection();
        void UseDefaultForSelection();
        void FinishEditing();
        void EditOtherSurfaces();
        void EditInitialConditions();

        std::string DescribeCondition(int surfaceId) const;
        static std::string FormatArea(double area);
    };
}

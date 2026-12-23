#pragma once

#include <memory>
#include <optional>
#include <string>

#include "HeatTransfer/Visualisation/ConsoleLogger.h"
#include "HeatTransfer/Visualisation/PartData.h"
#include "HeatTransfer/Visualisation/PartViewState.h"
#include "HeatTransfer/Visualisation/SetupState.h"
#include "HeatTransfer/Visualisation/SurfaceConditions.h"
#include "HeatTransfer/Visualisation/VolumeMesh.h"

namespace HeatTransfer::Visualisation
{
    class PartTab
    {
    public:
        PartTab(std::shared_ptr<ConsoleLogger> logger, std::shared_ptr<SetupState> setupState);
        void Render();

    private:
        static constexpr float PART_VIEW_WIDTH = 0.7f;
        static constexpr float SURFACE_TABLE_HEIGHT = 0.35f;
        static constexpr float OUTLINE_WIDTH = 2.0f;
        static constexpr double OUTLINE_LIFT = 0.4;

        static constexpr ImVec4 SURFACE_COLOUR = {0.66f, 0.68f, 0.71f, 1.0f};
        static constexpr ImVec4 SELECTED_COLOUR = {1.0f, 0.82f, 0.25f, 1.0f};
        static constexpr ImVec4 OUTLINE_COLOUR = {0.07f, 0.08f, 0.09f, 1.0f};

        static constexpr const char* FACE_NAMES[6] = {
            "left", "right", "top", "bottom", "front", "back"};

        static constexpr const char* LETTER_NAMES[2] = {"H", "T"};

        std::shared_ptr<ConsoleLogger> _logger;
        std::shared_ptr<SetupState> _setupState;
        std::shared_ptr<PartViewState> _state;
        std::shared_ptr<PartData> _partData;
        std::shared_ptr<SurfaceConditions> _surfaceConditions;

        bool HasPart() const;

        void UpdatePartData();
        void StartNewPart();
        void SplitPart();
        void ResetSurfaceConditions();
        void UpdateBoundaryConditions();
        void UpdatePartSurfaces();
        void UpdateBoxFaces();
        void ResizeBox();

        void CreateToolbar();
        void CreateSplitAngleSlider();
        void ChangeSplitAngle();

        void CreatePartView();
        void SetupAxes();
        void PlotSurfaces();
        std::vector<ImU32> BuildTriangleColours() const;
        ImVec4 GetSurfaceColour(int surfaceId) const;
        void PlotOutlines();
        std::vector<Eigen::Vector3d> BuildOutlinePoints() const;
        static Eigen::Vector3d GetDirectionTowardsCamera();
        static bool FacesCamera(const PartOutline& outline, const Eigen::Vector3d& towardsCamera);
        static std::vector<Eigen::Vector3d>
        CutIntoPieces(const Eigen::Vector3d& start, const Eigen::Vector3d& end, double maxLength);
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
        void EditLetters();
        void EditLetter(Core::LetterPatch& letter);
        void EditInitialConditions();

        std::string DescribeCondition(int surfaceId) const;
        static std::string FormatArea(double area);
    };
}

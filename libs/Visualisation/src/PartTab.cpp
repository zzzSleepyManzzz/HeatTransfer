#include "HeatTransfer/Visualisation/PartTab.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <vector>

#include <tracy/Tracy.hpp>

#include "HeatTransfer/Core/Faces.h"

#include "HeatTransfer/Visualisation/ConditionEditor.h"
#include "HeatTransfer/Visualisation/PlotsPanel.h"
#include "HeatTransfer/Visualisation/Theme.h"

namespace HeatTransfer::Visualisation
{
    PartTab::PartTab(std::shared_ptr<ConsoleLogger> logger, std::shared_ptr<SetupState> setupState)
        : _logger(logger)
        , _setupState(setupState)
        , _state(std::make_shared<PartViewState>(
              PartViewState{.ResetZoom = true, .ViewScale = 1.0f, .SplitAngleDegrees = 30}))
        , _surfaceConditions(std::make_shared<SurfaceConditions>())
    {
    }

    void PartTab::Render()
    {
        UpdatePartData();
        CreateToolbar();
        CreatePartView();
        ImGui::SameLine();
        CreateConditionsPanel();
    }

    bool PartTab::HasPart() const
    {
        return _setupState->SimulationConfig.PartGeometry.has_value();
    }

    void PartTab::UpdatePartData()
    {
        if (_setupState->PartChanged)
        {
            StartNewPart();
        }
        else if (!HasPart())
        {
            ResizeBox();
        }
    }

    void PartTab::StartNewPart()
    {
        SplitPart(); // Builds part data and outlines

        ResetSurfaceConditions();
        UpdateBoundaryConditions(); // Sets the BCs

        _state->ResetZoom = true;
        _setupState->PartChanged = false;
    }

    void PartTab::SplitPart()
    {
        _partData =
            std::make_shared<PartData>(_setupState->SimulationConfig, _state->SplitAngleDegrees);

        _state->SelectedSurfaceIds.clear();
        _state->HoveredSurfaceId.reset();
    }

    void PartTab::ResetSurfaceConditions()
    {
        if (HasPart())
        {
            _surfaceConditions->ResetForPart();
        }
        else
        {
            _surfaceConditions->ResetForBox(_setupState->SimulationConfig.BoundaryConditions);
        }
    }

    void PartTab::UpdateBoundaryConditions()
    {
        if (HasPart())
        {
            UpdatePartSurfaces();
        }
        else
        {
            UpdateBoxFaces();
        }
    }

    void PartTab::UpdatePartSurfaces()
    {
        Core::SurfaceBoundaryConditions partSurfaces;
        partSurfaces.SurfaceIds = _partData->GetSurfaceIds();

        for (int surfaceId = 0; surfaceId < (int)_partData->GetSurfaces().size(); surfaceId++)
        {
            partSurfaces.Surfaces.push_back(_surfaceConditions->Get(surfaceId));
        }

        _setupState->SimulationConfig.BoundaryConditions.PartSurfaces = partSurfaces;
    }

    void PartTab::UpdateBoxFaces()
    {
        auto& boundaryConditions = _setupState->SimulationConfig.BoundaryConditions;

        for (std::size_t i = 0; i < Core::Faces::ALL.size(); i++)
        {
            boundaryConditions.SetFace(Core::Faces::ALL[i], _surfaceConditions->Get((int)i));
        }

        boundaryConditions.PartSurfaces = std::nullopt;
    }

    void PartTab::ResizeBox()
    {
        _partData =
            std::make_shared<PartData>(_setupState->SimulationConfig, _state->SplitAngleDegrees);
    }

    void PartTab::CreateToolbar()
    {
        if (ImGui::Button("Reset view"))
        {
            _state->ResetZoom = true;
        }

        ImGui::SameLine();
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x * 0.25f);
        ImGui::SliderFloat("View scale", &_state->ViewScale, 0.5f, 5.0f, "%.2f");

        if (HasPart())
        {
            ImGui::SameLine();
            CreateSplitAngleSlider();
        }
    }

    void PartTab::CreateSplitAngleSlider()
    {
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x * 0.4f);
        ImGui::SliderInt("Split angle", &_state->SplitAngleDegrees, 1, 60, "%d°");

        if (ImGui::IsItemDeactivatedAfterEdit())
        {
            ChangeSplitAngle();
        }
    }

    void PartTab::ChangeSplitAngle()
    {
        const auto oldSurfaceIds = _partData->GetSurfaceIds();

        SplitPart();

        const int numMixedSurfaces =
            _surfaceConditions->MoveToNewSurfaces(oldSurfaceIds, _partData->GetSurfaceIds());

        if (numMixedSurfaces > 0)
        {
            _logger->Add(std::format("The new split angle joined surfaces with different boundary "
                                     "conditions, so {} went back to the default",
                                     numMixedSurfaces));
        }

        UpdateBoundaryConditions();
    }

    void PartTab::CreatePartView()
    {
        ImPlot3D::PushStyleVar(ImPlot3DStyleVar_ViewScaleFactor, _state->ViewScale);

        if (ImPlot3D::BeginPlot("## Part",
                                ImVec2(ImGui::GetContentRegionAvail().x * PART_VIEW_WIDTH, -1),
                                ImPlot3DFlags_NoPan | ImPlot3DFlags_NoZoom | ImPlot3DFlags_NoClip |
                                    ImPlot3DFlags_NoMouseText))
        {
            SetupAxes();
            PlotSurfaces();
            PlotOutlines();
            HandleMouse();

            ImPlot3D::EndPlot();
        }

        ImPlot3D::PopStyleVar();
    }

    void PartTab::SetupAxes()
    {
        const auto& parameters = _setupState->SimulationConfig.Parameters;

        PlotsPanel::SetupVolumeAxes(parameters.Columns - 1,
                                    parameters.Rows - 1,
                                    parameters.Layers - 1,
                                    parameters.GridSpacing,
                                    _state->ResetZoom);

        _state->ResetZoom = false;
    }

    void PartTab::PlotSurfaces()
    {
        VolumeMesh mesh;
        mesh.AddPartSurfaces(_partData->GetTriangles(),
                             _setupState->SimulationConfig.Parameters,
                             BuildTriangleColours());

        auto frontFaces = mesh.BuildFrontFaces(ImPlot3D::GetCurrentPlot()->Rotation);

        PlotsPanel::PlotMesh("##Surfaces", frontFaces, false);
    }

    std::vector<ImU32> PartTab::BuildTriangleColours() const
    {
        std::vector<ImU32> triangleColours;

        for (const int surfaceId : _partData->GetSurfaceIds())
        {
            triangleColours.push_back(ImGui::ColorConvertFloat4ToU32(GetSurfaceColour(surfaceId)));
        }

        return triangleColours;
    }

    ImVec4 PartTab::GetSurfaceColour(int surfaceId) const
    {
        if (_state->SelectedSurfaceIds.contains(surfaceId))
            return SELECTED_COLOUR;

        const ImVec4 colour = _surfaceConditions->IsSet(surfaceId)
                                  ? ConditionEditor::GetColour(_surfaceConditions->Get(surfaceId))
                                  : SURFACE_COLOUR;

        if (_state->HoveredSurfaceId == surfaceId)
            return ImLerp(colour, ImVec4(1.0f, 1.0f, 1.0f, 1.0f), 0.4f);

        return colour;
    }

    void PartTab::PlotOutlines()
    {
        const auto points = BuildOutlinePoints();

        if (points.empty())
            return;

        ImPlot3DSpec spec;
        spec.LineColor = OUTLINE_COLOUR;
        spec.LineWeight = OUTLINE_WIDTH;
        spec.Marker = ImPlot3DMarker_None;
        spec.Stride = sizeof(Eigen::Vector3d);
        spec.Flags = ImPlot3DLineFlags_Segments | ImPlot3DLineFlags_NoLegend;

        ImPlot3D::PlotLine(
            "##Outlines", &points[0].x(), &points[0].y(), &points[0].z(), (int)points.size(), spec);
    }

    std::vector<Eigen::Vector3d> PartTab::BuildOutlinePoints() const
    {
        const double gridSpacing = _setupState->SimulationConfig.Parameters.GridSpacing;
        const double maxLength = VolumeMesh::ComputeMaxEdge(_partData->GetTriangles(), gridSpacing);

        const auto towardsCamera = GetDirectionTowardsCamera();
        const Eigen::Vector3d lift = OUTLINE_LIFT * maxLength * towardsCamera;

        std::vector<Eigen::Vector3d> points;

        for (const auto& outline : _partData->GetOutlines())
        {
            if (!FacesCamera(outline, towardsCamera))
                continue;

            const Eigen::Vector3d start = outline.Start / gridSpacing + lift;
            const Eigen::Vector3d end = outline.End / gridSpacing + lift;
            const auto pieces = CutIntoPieces(start, end, maxLength);

            points.insert(points.end(), pieces.begin(), pieces.end());
        }

        return points;
    }

    Eigen::Vector3d PartTab::GetDirectionTowardsCamera()
    {
        const auto direction =
            ImPlot3D::GetCurrentPlot()->Rotation.Inverse() * ImPlot3DPoint(0.0, 0.0, 1.0);

        return Eigen::Vector3d(direction.x, direction.y, direction.z);
    }

    bool PartTab::FacesCamera(const PartOutline& outline, const Eigen::Vector3d& towardsCamera)
    {
        return outline.FirstNormal.dot(towardsCamera) > 0.0 ||
               outline.SecondNormal.dot(towardsCamera) > 0.0;
    }

    std::vector<Eigen::Vector3d> PartTab::CutIntoPieces(const Eigen::Vector3d& start,
                                                        const Eigen::Vector3d& end,
                                                        double maxLength)
    {
        const int numPieces = std::max(1, (int)std::ceil((end - start).norm() / maxLength));
        const Eigen::Vector3d step = (end - start) / numPieces;

        std::vector<Eigen::Vector3d> points;

        for (int piece = 0; piece < numPieces; piece++)
        {
            points.push_back(start + piece * step);
            points.push_back(start + (piece + 1) * step);
        }

        return points;
    }

    void PartTab::HandleMouse()
    {
        _state->HoveredSurfaceId = FindSurfaceUnderMouse();

        if (_state->HoveredSurfaceId.has_value())
        {
            ShowSurfaceTooltip(_state->HoveredSurfaceId.value());
        }

        if (ImPlot3D::GetCurrentPlot()->Hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
        {
            SelectSurface(_state->HoveredSurfaceId);
        }
    }

    std::optional<int> PartTab::FindSurfaceUnderMouse() const
    {
        if (!ImPlot3D::GetCurrentPlot()->Hovered)
            return std::nullopt;

        const double gridSpacing = _setupState->SimulationConfig.Parameters.GridSpacing;
        const auto [origin, direction] = ImPlot3D::PixelsToPlotRay(ImGui::GetMousePos());

        return _partData->FindClosestSurface(
            gridSpacing * Eigen::Vector3d(origin.x, origin.y, origin.z),
            Eigen::Vector3d(direction.x, direction.y, direction.z));
    }

    void PartTab::ShowSurfaceTooltip(int surfaceId) const
    {
        const auto& surface = _partData->GetSurfaces()[surfaceId];

        ImGui::SetTooltip("%s\n%s\n%s",
                          surface.Name.c_str(),
                          FormatArea(surface.Area).c_str(),
                          DescribeCondition(surfaceId).c_str());
    }

    void PartTab::SelectSurface(const std::optional<int>& surfaceId)
    {
        auto& selectedSurfaceIds = _state->SelectedSurfaceIds;

        if (!ImGui::GetIO().KeyCtrl)
        {
            selectedSurfaceIds.clear();
        }

        if (!surfaceId.has_value())
            return;

        ToggleSelection(surfaceId.value());

        if (selectedSurfaceIds.size() == 1)
        {
            StartEditing(*selectedSurfaceIds.begin());
        }
    }

    void PartTab::ToggleSelection(int surfaceId)
    {
        auto& selectedSurfaceIds = _state->SelectedSurfaceIds;

        if (selectedSurfaceIds.contains(surfaceId))
        {
            selectedSurfaceIds.erase(surfaceId);
        }
        else
        {
            selectedSurfaceIds.insert(surfaceId);
        }
    }

    void PartTab::StartEditing(int surfaceId)
    {
        _state->EditedSurfaceId = surfaceId;
        _state->EditedCondition = _surfaceConditions->Get(surfaceId);
    }

    void PartTab::CreateConditionsPanel()
    {
        ImGui::BeginChild("Conditions");
        ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x * 0.5f);

        CreateSurfaceTable();
        EditSelectedSurfaces();
        EditOtherSurfaces();
        EditLetters();
        EditInitialConditions();

        ImGui::PopItemWidth();
        ImGui::EndChild();
    }

    void PartTab::CreateSurfaceTable()
    {
        const auto surfaceIds = GetSurfaceIdsSetFirst();

        ImGui::SeparatorText(std::format("Surfaces ({})", surfaceIds.size()).c_str());

        if (ImGui::BeginTable("Surfaces",
                              3,
                              ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY |
                                  ImGuiTableFlags_BordersInnerH,
                              ImVec2(0, ImGui::GetContentRegionAvail().y * SURFACE_TABLE_HEIGHT)))
        {
            SetupSurfaceColumns();
            CreateSurfaceRows(surfaceIds);

            ImGui::EndTable();
        }
    }

    std::vector<int> PartTab::GetSurfaceIdsSetFirst() const
    {
        auto surfaceIds = _surfaceConditions->GetSetSurfaceIds();

        for (int surfaceId = 0; surfaceId < (int)_partData->GetSurfaces().size(); surfaceId++)
        {
            if (!_surfaceConditions->IsSet(surfaceId))
            {
                surfaceIds.push_back(surfaceId);
            }
        }

        return surfaceIds;
    }

    void PartTab::SetupSurfaceColumns()
    {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("Surface");
        ImGui::TableSetupColumn("Area");
        ImGui::TableSetupColumn("Condition");
        ImGui::TableHeadersRow();
    }

    void PartTab::CreateSurfaceRows(const std::vector<int>& surfaceIds)
    {
        ImGuiListClipper clipper;
        clipper.Begin((int)surfaceIds.size());

        while (clipper.Step())
        {
            for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; row++)
            {
                CreateSurfaceRow(surfaceIds[row]);
            }
        }
    }

    void PartTab::CreateSurfaceRow(int surfaceId)
    {
        const auto& surface = _partData->GetSurfaces()[surfaceId];

        ImGui::PushID(surfaceId);
        ImGui::TableNextRow();

        ImGui::TableNextColumn();
        CreateColourSquare(surfaceId);
        ImGui::SameLine();
        CreateSurfaceName(surfaceId);

        ImGui::TableNextColumn();
        ImGui::TextUnformatted(FormatArea(surface.Area).c_str());

        ImGui::TableNextColumn();
        ImGui::TextUnformatted(DescribeCondition(surfaceId).c_str());

        ImGui::PopID();
    }

    void PartTab::CreateColourSquare(int surfaceId) const
    {
        const float squareSize = ImGui::GetFontSize();

        ImGui::ColorButton("##Colour",
                           GetSurfaceColour(surfaceId),
                           ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoBorder,
                           ImVec2(squareSize, squareSize));
    }

    void PartTab::CreateSurfaceName(int surfaceId)
    {
        const auto& surfaces = _partData->GetSurfaces();
        const auto& surface = surfaces[surfaceId];

        if (ImGui::Selectable(surface.Name.c_str(),
                              _state->SelectedSurfaceIds.contains(surfaceId),
                              ImGuiSelectableFlags_SpanAllColumns))
        {
            SelectSurface(surfaceId);
        }

        if (ImGui::IsItemHovered())
        {
            _state->HoveredSurfaceId = surfaceId;
        }
    }

    void PartTab::EditSelectedSurfaces()
    {
        ImGui::SeparatorText("Selected surfaces");

        if (_state->SelectedSurfaceIds.empty())
        {
            ImGui::TextWrapped("Click a surface, Ctrl+click for several");
            return;
        }

        ShowSelectionSummary();
        EditSelectedCondition();
        CreateSelectionButtons();
    }

    void PartTab::ShowSelectionSummary() const
    {
        ImGui::Text("%zu selected, %s",
                    _state->SelectedSurfaceIds.size(),
                    FormatArea(ComputeSelectedArea()).c_str());
    }

    double PartTab::ComputeSelectedArea() const
    {
        double area = 0.0;

        for (const int surfaceId : _state->SelectedSurfaceIds)
        {
            const auto& surfaces = _partData->GetSurfaces();
            const auto& surface = surfaces[surfaceId];
            area += surface.Area;
        }

        return area;
    }

    void PartTab::EditSelectedCondition()
    {
        ImGui::PushID(_state->EditedSurfaceId);
        ConditionEditor::Edit(_state->EditedCondition);
        ImGui::PopID();
    }

    void PartTab::CreateSelectionButtons()
    {
        if (CreateApplyButton())
        {
            ApplyToSelection();
        }

        ImGui::SameLine();

        if (ImGui::Button("Use default", ImVec2(-1, 0)))
        {
            UseDefaultForSelection();
        }
    }

    bool PartTab::CreateApplyButton()
    {
        Theme::PushPrimaryButton();
        const bool isPressed =
            ImGui::Button("Apply", ImVec2(ImGui::GetContentRegionAvail().x * 0.5f, 0));
        Theme::PopPrimaryButton();

        return isPressed;
    }

    void PartTab::ApplyToSelection()
    {
        _surfaceConditions->Set(_state->SelectedSurfaceIds, _state->EditedCondition);
        FinishEditing();
    }

    void PartTab::UseDefaultForSelection()
    {
        _surfaceConditions->UseDefault(_state->SelectedSurfaceIds);
        FinishEditing();
    }

    void PartTab::FinishEditing()
    {
        UpdateBoundaryConditions();
        _state->SelectedSurfaceIds.clear();
    }

    void PartTab::EditOtherSurfaces()
    {
        ImGui::SeparatorText("All other surfaces (default)");
        ImGui::PushID("Default");

        if (ConditionEditor::Edit(_surfaceConditions->GetDefault()))
        {
            UpdateBoundaryConditions();
        }

        ImGui::PopID();
    }

    void PartTab::EditLetters()
    {
        if (HasPart())
            return;

        ImGui::SeparatorText("Letters (fixed temperature)");

        for (auto& letter : _setupState->SimulationConfig.BoundaryConditions.Letters)
        {
            EditLetter(letter);
        }
    }

    void PartTab::EditLetter(Core::LetterPatch& letter)
    {
        const char* name = LETTER_NAMES[(int)letter.Letter];

        ImGui::PushID(name);
        ImGui::Checkbox("##Enabled", &letter.Enabled);
        ImGui::SameLine();
        ImGui::Text("%s on the %s", name, FACE_NAMES[(int)letter.Surface]);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x * 0.5f);
        ConditionEditor::EditPositive("[K]", letter.Temperature);
        ImGui::PopID();
    }

    void PartTab::EditInitialConditions()
    {
        auto& initialConditions = _setupState->SimulationConfig.InitialConditions;

        if (!initialConditions.has_value())
            return;

        ImGui::SeparatorText("Initial conditions");

        if (ConditionEditor::EditPositive("Temperature [K]",
                                          _setupState->TemporaryInitialConditions.Temperature))
        {
            initialConditions = _setupState->TemporaryInitialConditions;
        }
    }

    std::string PartTab::DescribeCondition(int surfaceId) const
    {
        if (!_surfaceConditions->IsSet(surfaceId))
            return "Default";

        return ConditionEditor::Describe(_surfaceConditions->Get(surfaceId));
    }

    std::string PartTab::FormatArea(double area)
    {
        if (area >= 0.1)
            return std::format("{:.2f} m²", area);

        return std::format("{:.2f} mm²", area * 1e6);
    }
}

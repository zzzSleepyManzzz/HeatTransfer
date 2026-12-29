#include "HeatTransfer/Visualisation/SidePanel.h"

#include <exception>
#include <filesystem>
#include <format>

#include <imgui_stdlib.h>
#include <nfd.hpp>

#include "HeatTransfer/SimulationRunner/ExampleParts.h"
#include "HeatTransfer/SimulationRunner/PartImporter.h"
#include "HeatTransfer/SimulationRunner/ResultExporter.h"

#include "HeatTransfer/Visualisation/Theme.h"

namespace HeatTransfer::Visualisation
{
    SidePanel::SidePanel(std::shared_ptr<ConsoleLogger> logger,
                         std::shared_ptr<SetupState> setupState)
        : IPanel(logger), _setupState(setupState)
    {
        _setupState->PartPath = SimulationRunner::ExampleParts::GetDefaultPath().string();
        _setupState->PartName = std::filesystem::path(_setupState->PartPath).filename().string();
        _setupState->PartUnits = 0;
        _setupState->CellsAlongLongestSide = 200;
        _setupState->PartChanged = true;
        _setupState->ExportPath = (std::filesystem::current_path() / "results.vtk").string();
        _setupState->ImportPartRequested = false;
        _setupState->SimulationParametersRequested = false;
        _setupState->MaterialPropertiesRequested = false;
        _setupState->ExportResultsRequested = false;
        _setupState->ResetViewsRequested = false;
        _setupState->SimulationConfig = SimulationRunner::ExampleParts::CreateDefaultConfig();
        _setupState->TemporaryParameters = _setupState->SimulationConfig.Parameters;
    }

    void SidePanel::Render(std::shared_ptr<RendererModel> model)
    {
        _model = model;
        ShowSideBar();
    }

    void SidePanel::ShowSideBar()
    {
        ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse;
        ImVec2 workAreaPosition = ImGui::GetMainViewport()->WorkPos;
        ImVec2 workAreaSize = ImGui::GetMainViewport()->WorkSize;

        ImGui::SetNextWindowSize(ImVec2(workAreaSize.x / 5.0f, workAreaSize.y));
        ImGui::SetNextWindowPos(workAreaPosition);

        ImGui::Begin("Simulation", nullptr, windowFlags);
        {
            AddSetup();
            AddSummary();
        }
        ImGui::End();
    }

    void SidePanel::AddSetup()
    {
        if (_setupState->ImportPartRequested || _setupState->SimulationParametersRequested ||
            _setupState->MaterialPropertiesRequested || _setupState->ExportResultsRequested)
        {
            ImGui::SetNextItemOpen(true);
        }

        if (ImGui::CollapsingHeader("Setup", ImGuiTreeNodeFlags_DefaultOpen))
        {
            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            AddAnalysisTypeComboBox();

            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            AddImportPartButton();
            AddParametersButton();
            AddMaterialPropertiesButton();
            AddRunButton();
            AddExportResultsButton();
        }
    }

    void SidePanel::AddAnalysisTypeComboBox()
    {
        ImGui::AlignTextToFramePadding();
        ImGui::Text("Analysis type");

        ImGui::SameLine();
        ImGui::SetNextItemWidth(-1);

        const bool isTransient = _setupState->SimulationConfig.InitialConditions.has_value();
        int analysisType = isTransient ? 1 : 0;

        if (ImGui::Combo("##Analysis type",
                         &analysisType,
                         ANALYSIS_TYPE_OPTIONS,
                         IM_ARRAYSIZE(ANALYSIS_TYPE_OPTIONS)))
        {
            if (analysisType == 1)
                _setupState->SimulationConfig.InitialConditions =
                    _setupState->TemporaryInitialConditions;
            else
                _setupState->SimulationConfig.InitialConditions = std::nullopt;
        }
    }

    void SidePanel::AddImportPartButton()
    {
        if (ImGui::Button("Import part", ImVec2(-1, 0)) || _setupState->ImportPartRequested)
        {
            _setupState->ImportPartRequested = false;
            _setupState->PartError.clear();

            ImGui::OpenPopup("Import part geometry");
        }

        SetupPopupWindow();

        if (ImGui::BeginPopupModal(
                "Import part geometry", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        {
            AddPopupHeader("Import an STL file or choose an example part",
                           "Press Run to start a new run with it");

            AddExamplePartCombo();
            AddImportPartInputs();
            AddLoadedPartSummary();

            ImGui::Dummy(ImVec2(0.0f, 5.0f));
            ImGui::TextWrapped("Set its boundary conditions in the Part tab");

            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            AddImportPartPopupButtons();

            ImGui::EndPopup();
        }

        ImGui::Dummy(ImVec2(0.0f, 5.0f));
    }

    void SidePanel::SetupPopupWindow()
    {
        ImVec2 displaySize = ImGui::GetIO().DisplaySize;

        ImGui::SetNextWindowSize(ImVec2(displaySize.x * 1.0f / 3.0f, displaySize.y * 2.0f / 3.0f));

        ImGui::SetNextWindowPos(
            ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    }

    void SidePanel::AddPopupHeader(const char* firstLine, const char* secondLine)
    {
        ImGui::Dummy(ImVec2(0.0f, 5.0f));

        ImGui::TextUnformatted(firstLine);
        ImGui::TextUnformatted(secondLine);

        ImGui::Dummy(ImVec2(0.0f, 5.0f));

        ImGui::Separator();

        ImGui::Dummy(ImVec2(0.0f, 5.0f));
    }

    void SidePanel::AddExamplePartCombo()
    {
        if (ImGui::BeginCombo("Example parts", "Choose an example"))
        {
            for (const auto& path : SimulationRunner::ExampleParts::FindPaths())
            {
                if (ImGui::Selectable(path.filename().string().c_str()))
                {
                    _setupState->PartPath = path.string();
                    _setupState->PartUnits = 0;
                }
            }

            ImGui::EndCombo();
        }
    }

    void SidePanel::AddImportPartInputs()
    {
        if (AddPathInputWithBrowseButton("STL file path", _setupState->PartPath))
        {
            BrowseForPart();
        }

        ImGui::Combo("Units", &_setupState->PartUnits, UNIT_OPTIONS, IM_ARRAYSIZE(UNIT_OPTIONS));

        if (ImGui::InputInt("Cells along the longest side", &_setupState->CellsAlongLongestSide))
        {
            _setupState->CellsAlongLongestSide = std::max(3, _setupState->CellsAlongLongestSide);
        }
    }

    bool SidePanel::AddPathInputWithBrowseButton(const char* label, std::string& path)
    {
        const ImGuiStyle& style = ImGui::GetStyle();
        const float browseButtonWidth =
            ImGui::CalcTextSize("Browse...").x + style.FramePadding.x * 2.0f;

        ImGui::PushID(label);

        ImGui::SetNextItemWidth(ImGui::CalcItemWidth() - browseButtonWidth -
                                style.ItemInnerSpacing.x);
        ImGui::InputText("##Path", &path);

        ImGui::SameLine(0.0f, style.ItemInnerSpacing.x);
        const bool isPressed = ImGui::Button("Browse...");

        ImGui::SameLine(0.0f, style.ItemInnerSpacing.x);
        ImGui::TextUnformatted(label);

        ImGui::PopID();

        return isPressed;
    }

    void SidePanel::BrowseForPart()
    {
        NFD::Guard guard;
        NFD::UniquePath path;
        const nfdfilteritem_t filter = {"STL files", "stl"};

        const std::filesystem::path folder =
            std::filesystem::path(_setupState->PartPath).parent_path();
        const nfdresult_t result = NFD::OpenDialog(
            path, &filter, 1, std::filesystem::is_directory(folder) ? folder.c_str() : nullptr);

        if (result == NFD_OKAY)
        {
            _setupState->PartPath = path.get();
        }
        else if (result == NFD_ERROR)
        {
            _setupState->PartError = NFD::GetError();
        }
    }

    void SidePanel::AddLoadedPartSummary()
    {
        ImGui::Text("Loaded part: %zu triangles",
                    _setupState->SimulationConfig.PartGeometry.size());

        const auto& parameters = _setupState->SimulationConfig.Parameters;

        ImGui::Text("Grid: %d x %d x %d points, %.3g mm spacing",
                    parameters.Columns,
                    parameters.Rows,
                    parameters.Layers,
                    parameters.GridSpacing * 1000.0);

        if (!_setupState->PartError.empty())
        {
            ImGui::TextColored(ERROR_COLOUR, "%s", _setupState->PartError.c_str());
        }
    }

    void SidePanel::AddImportPartPopupButtons()
    {
        if (AddOkButton())
        {
            if (ImportPart())
            {
                ImGui::CloseCurrentPopup();
            }
        }

        if (AddCancelButton())
        {
            ImGui::CloseCurrentPopup();
        }
    }

    bool SidePanel::AddOkButton()
    {
        ImVec2 displaySize = ImGui::GetIO().DisplaySize;

        const bool isPressed = ImGui::Button("OK", ImVec2(displaySize.x * 1.0f / 6.0f, 0));
        ImGui::SetItemDefaultFocus();
        ImGui::SameLine();

        return isPressed;
    }

    bool SidePanel::AddCancelButton()
    {
        return ImGui::Button("Cancel", ImVec2(-1, 0));
    }

    bool SidePanel::ImportPart()
    {
        try
        {
            const auto partGeometry = SimulationRunner::PartImporter::Import(
                _setupState->PartPath, METRES_PER_UNIT[_setupState->PartUnits]);

            const auto parameters = SimulationRunner::PartImporter::FitGridToPart(
                partGeometry,
                _setupState->CellsAlongLongestSide,
                _setupState->SimulationConfig.Parameters);

            const long long points =
                (long long)parameters.Rows * parameters.Columns * parameters.Layers;

            if (points > MAX_GRID_POINTS)
            {
                _setupState->PartError = std::format(
                    "The grid would have {:.1f} million points, over the limit of {} million. Use "
                    "fewer cells along the longest side",
                    (double)points / 1e6,
                    MAX_GRID_POINTS / 1'000'000);

                return false;
            }

            UpdatePart(partGeometry, parameters);
            LogImportedPart();

            return true;
        }
        catch (const std::exception& exception)
        {
            _setupState->PartError = exception.what();

            return false;
        }
    }

    void SidePanel::UpdatePart(const std::vector<Core::Triangle>& partGeometry,
                               const Core::SimulationParameters& parameters)
    {
        _setupState->PartChanged = _setupState->SimulationConfig.PartGeometry != partGeometry;

        if (_setupState->PartChanged)
        {
            _setupState->SimulationConfig.BoundaryConditions = {};
        }

        _setupState->PartName = std::filesystem::path(_setupState->PartPath).filename().string();
        _setupState->SimulationConfig.PartGeometry = partGeometry;
        _setupState->SimulationConfig.Parameters = parameters;
        _setupState->TemporaryParameters = parameters;
    }

    void SidePanel::LogImportedPart()
    {
        const auto& parameters = _setupState->SimulationConfig.Parameters;

        _logger->Add(std::format("Imported {}: {} triangles on a grid of {} x {} x {} points, "
                                 "with a spacing of {:.3g} mm",
                                 _setupState->PartName,
                                 _setupState->SimulationConfig.PartGeometry.size(),
                                 parameters.Columns,
                                 parameters.Rows,
                                 parameters.Layers,
                                 parameters.GridSpacing * 1000.0));
    }

    void SidePanel::AddParametersButton()
    {
        if (ImGui::Button("Simulation parameters", ImVec2(-1, 0)) ||
            _setupState->SimulationParametersRequested)
        {
            _setupState->SimulationParametersRequested = false;

            ImGui::OpenPopup("Modify simulation parameters");
        }

        SetupPopupWindow();

        if (ImGui::BeginPopupModal(
                "Modify simulation parameters", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        {
            AddPopupHeader("Set new simulation parameters here",
                           "Press Run to start a new run with them");

            AddSolverParameterInputs();
            AddSolverOptionCombos();
            AddTransientParameterInputs();

            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            AddParametersPopupButtons();

            ImGui::EndPopup();
        }

        ImGui::Dummy(ImVec2(0.0f, 5.0f));
    }

    void SidePanel::AddSolverParameterInputs()
    {
        auto& parameters = _setupState->TemporaryParameters;

        if (ImGui::InputDouble(
                "Residual tolerance", &parameters.ResidualTolerance, 0.0, 0.0, "%.10f"))
        {
            parameters.ResidualTolerance = std::max(1e-10, parameters.ResidualTolerance);
        }
        if (ImGui::InputDouble("Error tolerance", &parameters.ErrorTolerance, 0.0, 0.0, "%.10f"))
        {
            parameters.ErrorTolerance = std::max(1e-10, parameters.ErrorTolerance);
        }
        if (ImGui::InputDouble("Relaxation factor", &parameters.RelaxationFactor))
        {
            parameters.RelaxationFactor = std::clamp(parameters.RelaxationFactor, 0.01, 1.99);
        }
        if (ImGui::InputInt("Max iterations", &parameters.MaxIterations))
        {
            parameters.MaxIterations = std::max(1, parameters.MaxIterations);
        }
    }

    void SidePanel::AddSolverOptionCombos()
    {
        auto& parameters = _setupState->TemporaryParameters;

        if (ImGui::Combo("Residual tracking metric",
                         &_setupState->ResidualTrackingMetric,
                         TRACKER_OPTIONS,
                         IM_ARRAYSIZE(TRACKER_OPTIONS)))
        {
            parameters.ResidualTrackingMetric = TRACKER_ARRAY[_setupState->ResidualTrackingMetric];
        }
        if (ImGui::Combo("Error tracking metric",
                         &_setupState->ErrorTrackingMetric,
                         TRACKER_OPTIONS,
                         IM_ARRAYSIZE(TRACKER_OPTIONS)))
        {
            parameters.ErrorTrackingMetric = TRACKER_ARRAY[_setupState->ErrorTrackingMetric];
        }
        if (ImGui::Combo("Smoother",
                         &_setupState->Smoother,
                         SMOOTHER_OPTIONS,
                         IM_ARRAYSIZE(SMOOTHER_OPTIONS)))
        {
            parameters.Smoother = SMOOTHER_ARRAY[_setupState->Smoother];
        }
    }

    void SidePanel::AddTransientParameterInputs()
    {
        auto& parameters = _setupState->TemporaryParameters;

        ImGui::SeparatorText("Transient simulation");

        if (ImGui::InputDouble("Time step [s]", &parameters.TimeStep))
        {
            parameters.TimeStep = std::max(1e-6, parameters.TimeStep);
        }
        if (ImGui::InputInt("Number of time steps", &parameters.NumberOfTimeSteps))
        {
            parameters.NumberOfTimeSteps = std::max(1, parameters.NumberOfTimeSteps);
        }

        ImGui::Text("Simulated time: %.6g s", parameters.NumberOfTimeSteps * parameters.TimeStep);
    }

    void SidePanel::AddParametersPopupButtons()
    {
        if (AddOkButton())
        {
            _setupState->SimulationConfig.Parameters = _setupState->TemporaryParameters;

            ImGui::CloseCurrentPopup();
        }

        if (AddCancelButton())
        {
            ResetTemporaryParameters();

            ImGui::CloseCurrentPopup();
        }
    }

    void SidePanel::ResetTemporaryParameters()
    {
        const auto& parameters = _setupState->SimulationConfig.Parameters;

        _setupState->TemporaryParameters = parameters;
        _setupState->Smoother = (int)parameters.Smoother;
        _setupState->ResidualTrackingMetric = (int)parameters.ResidualTrackingMetric;
        _setupState->ErrorTrackingMetric = (int)parameters.ErrorTrackingMetric;
    }

    void SidePanel::AddMaterialPropertiesButton()
    {
        if (ImGui::Button("Material properties", ImVec2(-1, 0)) ||
            _setupState->MaterialPropertiesRequested)
        {
            _setupState->MaterialPropertiesRequested = false;

            ImGui::OpenPopup("Modify material properties");
        }

        SetupPopupWindow();

        if (ImGui::BeginPopupModal(
                "Modify material properties", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        {
            AddPopupHeader("Set new material properties here",
                           "Press Run to start a new run with them");

            AddMaterialPropertyInputs();

            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            AddMaterialPropertiesPopupButtons();

            ImGui::EndPopup();
        }

        ImGui::Dummy(ImVec2(0.0f, 5.0f));
    }

    void SidePanel::AddMaterialPropertyInputs()
    {
        auto& materialProperties = _setupState->TemporaryMaterialProperties;

        if (ImGui::InputDouble("Thermal conductivity [W/(m K)]",
                               &materialProperties.ThermalConductivity))
        {
            materialProperties.ThermalConductivity =
                std::max(1e-6, materialProperties.ThermalConductivity);
        }
        if (ImGui::InputDouble("Density [kg/m³]", &materialProperties.Density))
        {
            materialProperties.Density = std::max(1e-6, materialProperties.Density);
        }
        if (ImGui::InputDouble("Specific heat capacity [J/(kg K)]",
                               &materialProperties.SpecificHeatCapacity))
        {
            materialProperties.SpecificHeatCapacity =
                std::max(1e-6, materialProperties.SpecificHeatCapacity);
        }

        ImGui::InputDouble("Internal heat generation [W/m³]",
                           &materialProperties.InternalHeatGeneration);
    }

    void SidePanel::AddMaterialPropertiesPopupButtons()
    {
        if (AddOkButton())
        {
            _setupState->SimulationConfig.MaterialProperties =
                _setupState->TemporaryMaterialProperties;

            ImGui::CloseCurrentPopup();
        }

        if (AddCancelButton())
        {
            _setupState->TemporaryMaterialProperties =
                _setupState->SimulationConfig.MaterialProperties;

            ImGui::CloseCurrentPopup();
        }
    }

    void SidePanel::AddRunButton()
    {
        const bool isRunning = _model->IsSimulationRunning();
        const bool isWellPosed = _setupState->SimulationConfig.BoundaryConditions.IsWellPosed();
        const ImVec2 buttonSize(-1, 1.4f * ImGui::GetFrameHeight());

        ImGui::BeginDisabled(!isRunning && !isWellPosed);

        if (!isRunning)
        {
            Theme::PushPrimaryButton();
        }

        if (ImGui::Button(isRunning ? "Cancel" : "Run", buttonSize))
        {
            if (isRunning)
                _model->CancelSimulation();
            else
                StartSimulation();
        }

        if (!isRunning)
        {
            Theme::PopPrimaryButton();
        }

        ImGui::EndDisabled();

        if (!isWellPosed)
        {
            ImGui::PushStyleColor(ImGuiCol_Text, ERROR_COLOUR);
            ImGui::TextWrapped("At least one surface needs a fixed temperature or convection");
            ImGui::PopStyleColor();
        }

        ImGui::Dummy(ImVec2(0.0f, 5.0f));
    }

    void SidePanel::StartSimulation()
    {
        auto config = std::make_shared<HeatTransfer::SimulationRunner::SimulationConfig>(
            _setupState->SimulationConfig);

        _model->UpdateModel(config);
    }

    void SidePanel::AddExportResultsButton()
    {
        ImGui::BeginDisabled(_model->IsSimulationRunning());

        if (ImGui::Button("Export results", ImVec2(-1, 0)) || _setupState->ExportResultsRequested)
        {
            _setupState->ExportResultsRequested = false;
            _setupState->ExportError.clear();

            ImGui::OpenPopup("Export results");
        }

        ImGui::EndDisabled();

        SetupPopupWindow();

        if (ImGui::BeginPopupModal("Export results", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        {
            AddPopupHeader("Export the results to a VTK file for ParaView",
                           "Threshold PointMask at 1 to show only the part");

            AddExportPathInput();

            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            AddExportResultsPopupButtons();

            ImGui::EndPopup();
        }

        ImGui::Dummy(ImVec2(0.0f, 5.0f));
    }

    void SidePanel::AddExportPathInput()
    {
        if (AddPathInputWithBrowseButton("VTK file path", _setupState->ExportPath))
        {
            BrowseForExportPath();
        }

        if (!_setupState->ExportError.empty())
        {
            ImGui::TextColored(ERROR_COLOUR, "%s", _setupState->ExportError.c_str());
        }
    }

    void SidePanel::BrowseForExportPath()
    {
        NFD::Guard guard;
        NFD::UniquePath path;
        const nfdfilteritem_t filter = {"VTK files", "vtk"};

        const std::filesystem::path exportPath(_setupState->ExportPath);
        const std::filesystem::path folder = exportPath.parent_path();
        const nfdresult_t result =
            NFD::SaveDialog(path,
                            &filter,
                            1,
                            std::filesystem::is_directory(folder) ? folder.c_str() : nullptr,
                            exportPath.filename().c_str());

        if (result == NFD_OKAY)
        {
            _setupState->ExportPath = path.get();
        }
        else if (result == NFD_ERROR)
        {
            _setupState->ExportError = NFD::GetError();
        }
    }

    void SidePanel::AddExportResultsPopupButtons()
    {
        if (AddOkButton())
        {
            if (ExportResults())
            {
                ImGui::CloseCurrentPopup();
            }
        }

        if (AddCancelButton())
        {
            ImGui::CloseCurrentPopup();
        }
    }

    bool SidePanel::ExportResults()
    {
        try
        {
            SimulationRunner::ResultExporter::Export(_setupState->ExportPath,
                                                     *_model->GetSimulationConfig(),
                                                     *_model->GetSimulationOutput());

            _logger->Add(std::format("Exported results to {}", _setupState->ExportPath));

            return true;
        }
        catch (const std::exception& exception)
        {
            _setupState->ExportError = exception.what();

            return false;
        }
    }

    void SidePanel::AddSummary()
    {
        if (ImGui::CollapsingHeader("Summary", ImGuiTreeNodeFlags_DefaultOpen))
        {
            // For now, statistics will use the full Temperature tensor, not the downsampled slices

            auto statisticsData = _model->GetStatisticsData();

            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            AddRunStatus(*statisticsData);

            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            AddRunSummary(*statisticsData);
            AddTemperatureSummary(*statisticsData);
            AddFinalIterationSummary(*statisticsData);
        }
    }

    void SidePanel::AddRunStatus(const StatisticsData& statisticsData)
    {
        if (_model->IsSimulationRunning())
        {
            const int timeStep = _model->GetCurrentTimeStep();

            const std::string progress =
                timeStep > 0 ? std::format("Time step {}", timeStep)
                             : std::format("Iteration {}", _model->GetCurrentIteration());

            AddStatusLine(RUNNING_COLOUR, "Running", progress);
        }
        else if (statisticsData.IsConverged())
        {
            AddStatusLine(CONVERGED_COLOUR, "Converged", "Residual below tolerance");
        }
        else
        {
            AddStatusLine(NOT_CONVERGED_COLOUR, "Not converged", "Residual above tolerance");
        }
    }

    void
    SidePanel::AddStatusLine(const ImVec4& colour, const char* status, const std::string& detail)
    {
        const float dotRadius = 0.25f * ImGui::GetFontSize();

        ImGui::Dummy(ImVec2(2.0f * dotRadius, ImGui::GetTextLineHeight()));

        const ImVec2 dotMin = ImGui::GetItemRectMin();
        const ImVec2 dotMax = ImGui::GetItemRectMax();
        const ImVec2 dotCentre(0.5f * (dotMin.x + dotMax.x), 0.5f * (dotMin.y + dotMax.y));

        ImGui::GetWindowDrawList()->AddCircleFilled(
            dotCentre, dotRadius, ImGui::GetColorU32(colour));

        ImGui::SameLine();
        ImGui::TextColored(colour, "%s", status);
        ImGui::SameLine();
        ImGui::TextColored(LABEL_COLOUR, "%s", detail.c_str());
    }

    void SidePanel::AddRunSummary(const StatisticsData& statisticsData)
    {
        const auto config = _model->GetSimulationConfig();
        const auto& parameters = config->Parameters;
        const bool isTransient = config->InitialConditions.has_value();

        ImGui::SeparatorText("Run");

        AddSummaryRow("Analysis", isTransient ? "Transient" : "Steady-state");
        AddSummaryRow(
            "Grid",
            std::format("{} × {} × {}", parameters.Columns, parameters.Rows, parameters.Layers));
        AddSummaryRow("Spacing", std::format("{:.3g} mm", parameters.GridSpacing * 1000.0));

        if (isTransient)
        {
            AddSummaryRow("Time steps",
                          std::format("{}", _model->GetRenderFrameData()->GetNumberOfTimeSteps()));
        }

        AddSummaryRow("Iterations", std::format("{}", statisticsData.GetTotalIterations()));
        AddSummaryRow("Solve time", std::format("{:.2f} s", statisticsData.GetDurationInSeconds()));

        ImGui::Dummy(ImVec2(0.0f, 5.0f));
    }

    void SidePanel::AddSummaryRow(const char* label, const std::string& value)
    {
        ImGui::TextColored(LABEL_COLOUR, "%s", label);
        ImGui::SameLine();
        AddRightAlignedText(value);
    }

    void SidePanel::AddRightAlignedText(const std::string& text)
    {
        const float textWidth = ImGui::CalcTextSize(text.c_str()).x;

        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - textWidth);
        ImGui::TextUnformatted(text.c_str());
    }

    void SidePanel::AddTemperatureSummary(const StatisticsData& statisticsData)
    {
        ImGui::SeparatorText("Temperature");

        AddSummaryRow("Maximum", std::format("{:.2f} K", statisticsData.GetMaxTemperature()));
        AddSummaryRow("Minimum", std::format("{:.2f} K", statisticsData.GetMinTemperature()));
        AddSummaryRow("Mean", std::format("{:.2f} K", statisticsData.GetMeanTemperature()));

        ImGui::Dummy(ImVec2(0.0f, 5.0f));
    }

    void SidePanel::AddFinalIterationSummary(const StatisticsData& statisticsData)
    {
        const auto& finalError = statisticsData.GetFinalError();
        const auto& finalResidual = statisticsData.GetFinalResidual();

        ImGui::SeparatorText("Final iteration");

        if (ImGui::BeginTable("Final iteration", 3, ImGuiTableFlags_SizingStretchProp))
        {
            AddFinalIterationHeader();
            AddFinalIterationRow("Max", finalError.ErrorMax, finalResidual.ResidualMax);
            AddFinalIterationRow("Mean", finalError.ErrorMean, finalResidual.ResidualMean);
            AddFinalIterationRow("RMS", finalError.ErrorRMS, finalResidual.ResidualRMS);

            ImGui::EndTable();
        }
    }

    void SidePanel::AddFinalIterationHeader()
    {
        ImGui::TableNextRow();
        ImGui::TableNextColumn();

        ImGui::PushStyleColor(ImGuiCol_Text, LABEL_COLOUR);

        ImGui::TableNextColumn();
        AddRightAlignedText("Error");
        ImGui::TableNextColumn();
        AddRightAlignedText("Residual");

        ImGui::PopStyleColor();
    }

    void SidePanel::AddFinalIterationRow(const char* label, double error, double residual)
    {
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::TextColored(LABEL_COLOUR, "%s", label);
        ImGui::TableNextColumn();
        AddRightAlignedText(std::format("{:.2e}", error));
        ImGui::TableNextColumn();
        AddRightAlignedText(std::format("{:.2e}", residual));
    }
}

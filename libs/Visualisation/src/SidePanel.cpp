#include "HeatTransfer/Visualisation/SidePanel.h"

#include <exception>
#include <filesystem>
#include <format>

#include <imgui_stdlib.h>

#include "HeatTransfer/SimulationRunner/PartImporter.h"

#include "HeatTransfer/Visualisation/Theme.h"

namespace HeatTransfer::Visualisation
{
    SidePanel::SidePanel(std::shared_ptr<ConsoleLogger> logger)
        : IPanel(logger), _setupState(std::make_shared<SetupState>())
    {
        _setupState->PartUnits = 0;
        _setupState->CellsAlongLongestSide = 200;
    }

    void SidePanel::Render(std::shared_ptr<RendererModel> model)
    {
        _model = model;
        ShowSideBar();
    }

    void SidePanel::ShowSideBar()
    {
        ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse;
        ImVec2 displaySize = ImGui::GetIO().DisplaySize;

        ImGui::SetNextWindowSize(ImVec2(displaySize.x / 5.0f, displaySize.y));
        ImGui::SetNextWindowPos(ImVec2(0, 0));

        ImGui::Begin("Side Bar", nullptr, windowFlags);
        {
            AddProgress();
            AddSetup();
            AddStatistics();
        }
        ImGui::End();
    }

    void SidePanel::AddProgress()
    {
        if (_model->IsSimulationRunning())
        {
            if (_model->GetCurrentTimeStep() > 0)
                ImGui::Text("Simulation running... time step %d", _model->GetCurrentTimeStep());
            else
                ImGui::Text("Simulation running... iteration %d", _model->GetCurrentIteration());

            ImGui::Separator();
        }
    }

    void SidePanel::AddSetup()
    {
        if (ImGui::CollapsingHeader("Setup", ImGuiTreeNodeFlags_DefaultOpen))
        {
            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            // Analysis type combo box

            ImGui::AlignTextToFramePadding();
            ImGui::Text("Analysis type");

            ImGui::SameLine();
            ImGui::SetNextItemWidth(-1);

            const bool transientOn = _setupState->SimulationConfig.InitialConditions.has_value();
            int analysisType = transientOn ? 1 : 0;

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

            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            // Add part, parameters, material properties, boundary and initial conditions buttons

            AddPartGeometryButton();
            AddParametersButton();
            AddMaterialPropertiesButton();
            AddBoundaryConditionsButton();
            AddInitialConditionsButton();
            AddRunButton();
        }
    }

    void SidePanel::AddPartGeometryButton()
    {
        if (ImGui::Button("Part Geometry", ImVec2(-1, 0)))
        {
            _setupState->PartError.clear();

            ImGui::OpenPopup("Import part geometry");
        }

        ImVec2 displaySize = ImGui::GetIO().DisplaySize;

        ImGui::SetNextWindowSize(ImVec2(displaySize.x * 1.0f / 3.0f, displaySize.y * 2.0f / 3.0f));

        ImGui::SetNextWindowPos(
            ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

        if (ImGui::BeginPopupModal("Import part geometry", NULL, ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            ImGui::Text("Import an STL file to simulate a part instead of the whole box");
            ImGui::Text("Press Run to start a new run with it");

            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            ImGui::Separator();

            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            ImGui::InputText("STL file path", &_setupState->PartPath);

            ImGui::Combo(
                "Units", &_setupState->PartUnits, UNIT_OPTIONS, IM_ARRAYSIZE(UNIT_OPTIONS));

            if (ImGui::InputInt("Cells along the longest side",
                                &_setupState->CellsAlongLongestSide))
            {
                _setupState->CellsAlongLongestSide =
                    std::max(3, _setupState->CellsAlongLongestSide);
            }

            const auto& partGeometry = _setupState->SimulationConfig.PartGeometry;

            if (partGeometry.has_value())
            {
                ImGui::Text("Loaded part: %zu triangles", partGeometry.value().size());
            }

            if (!_setupState->PartError.empty())
            {
                ImGui::TextColored(
                    ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "%s", _setupState->PartError.c_str());
            }

            ImGui::Dummy(ImVec2(0.0f, 5.0f));
            ImGui::TextWrapped("Boundary conditions act where the part touches the faces of the "
                               "grid. Its other surfaces are insulated");

            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            ImGui::BeginDisabled(!partGeometry.has_value());

            if (ImGui::Button("Remove part", ImVec2(-1, 0)))
            {
                _setupState->SimulationConfig.PartGeometry = std::nullopt;

                _logger->Add("Removed the part, so the whole box is simulated");

                ImGui::CloseCurrentPopup();
            }

            ImGui::EndDisabled();

            if (ImGui::Button("OK", ImVec2(displaySize.x * 1.0f / 6.0f, 0)))
            {
                if (ImportPart())
                {
                    ImGui::CloseCurrentPopup();
                }
            }
            ImGui::SetItemDefaultFocus();
            ImGui::SameLine();

            if (ImGui::Button("Cancel", ImVec2(-1, 0)))
            {
                ImGui::CloseCurrentPopup();
            }

            ImGui::EndPopup();
        }

        ImGui::Dummy(ImVec2(0.0f, 5.0f));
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
                    points / 1e6,
                    MAX_GRID_POINTS / 1'000'000);

                return false;
            }

            _setupState->SimulationConfig.PartGeometry = partGeometry;
            _setupState->SimulationConfig.Parameters = parameters;
            _setupState->TemporaryParameters = parameters;

            _logger->Add(
                std::format("Imported {}: {} triangles on a grid of {} x {} x {} points, "
                            "with a spacing of {:.3g} mm",
                            std::filesystem::path(_setupState->PartPath).filename().string(),
                            partGeometry.size(),
                            parameters.Columns,
                            parameters.Rows,
                            parameters.Layers,
                            parameters.GridSpacing * 1000.0));

            return true;
        }
        catch (const std::exception& exception)
        {
            _setupState->PartError = exception.what();

            return false;
        }
    }

    void SidePanel::AddParametersButton()
    {
        if (ImGui::Button("Simulation Parameters", ImVec2(-1, 0)))
        {
            ImGui::OpenPopup("Modify simulation parameters");
        }

        ImVec2 displaySize = ImGui::GetIO().DisplaySize;

        ImGui::SetNextWindowSize(ImVec2(displaySize.x * 1.0f / 3.0f, displaySize.y * 2.0f / 3.0f));

        ImGui::SetNextWindowPos(
            ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

        if (ImGui::BeginPopupModal(
                "Modify simulation parameters", NULL, ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            ImGui::Text("Set new simulation parameters here");
            ImGui::Text("Press Run to start a new run with them");

            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            ImGui::Separator();

            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            const bool hasPart = _setupState->SimulationConfig.PartGeometry.has_value();

            ImGui::BeginDisabled(hasPart);

            if (ImGui::InputInt("Number of rows (y, width)",
                                &_setupState->TemporaryParameters.Rows))
            {
                _setupState->TemporaryParameters.Rows =
                    std::max(4, _setupState->TemporaryParameters.Rows);
            }
            if (ImGui::InputInt("Number of columns (x, length)",
                                &_setupState->TemporaryParameters.Columns))
            {
                _setupState->TemporaryParameters.Columns =
                    std::max(4, _setupState->TemporaryParameters.Columns);
            }
            if (ImGui::InputInt("Number of layers (z, height)",
                                &_setupState->TemporaryParameters.Layers))
            {
                _setupState->TemporaryParameters.Layers =
                    std::max(4, _setupState->TemporaryParameters.Layers);
            }

            // Shown in millimetres, stored in metres
            double gridSpacingMm = _setupState->TemporaryParameters.GridSpacing * 1000.0;

            if (ImGui::InputDouble("Grid spacing [mm]", &gridSpacingMm))
            {
                _setupState->TemporaryParameters.GridSpacing =
                    std::max(1e-3, gridSpacingMm) / 1000.0;
            }

            ImGui::EndDisabled();

            const auto& parameters = _setupState->TemporaryParameters;

            ImGui::Text("Plate size: %.3g x %.3g x %.3g m",
                        (parameters.Columns - 1) * parameters.GridSpacing,
                        (parameters.Rows - 1) * parameters.GridSpacing,
                        (parameters.Layers - 1) * parameters.GridSpacing);

            if (hasPart)
            {
                ImGui::Text("The grid is fitted to the part. Change it in Part Geometry");
            }

            if (ImGui::InputDouble("Residual tolerance",
                                   &_setupState->TemporaryParameters.ResidualTolerance,
                                   0.0,
                                   0.0,
                                   "%.10f"))
            {
                _setupState->TemporaryParameters.ResidualTolerance =
                    std::max(1e-10, _setupState->TemporaryParameters.ResidualTolerance);
            }
            if (ImGui::InputDouble("Error tolerance",
                                   &_setupState->TemporaryParameters.ErrorTolerance,
                                   0.0,
                                   0.0,
                                   "%.10f"))
            {
                _setupState->TemporaryParameters.ErrorTolerance =
                    std::max(1e-10, _setupState->TemporaryParameters.ErrorTolerance);
            }
            if (ImGui::InputDouble("Relaxation factor",
                                   &_setupState->TemporaryParameters.RelaxationFactor))
            {
                _setupState->TemporaryParameters.RelaxationFactor =
                    std::clamp(_setupState->TemporaryParameters.RelaxationFactor, 0.01, 1.99);
            }
            if (ImGui::InputInt("Max iterations", &_setupState->TemporaryParameters.MaxIterations))
            {
                _setupState->TemporaryParameters.MaxIterations =
                    std::max(1, _setupState->TemporaryParameters.MaxIterations);
            }
            if (ImGui::Combo("Residual tracking metric",
                             &_setupState->ResidualTrackingMetric,
                             TRACKER_OPTIONS,
                             IM_ARRAYSIZE(TRACKER_OPTIONS)))
            {
                _setupState->TemporaryParameters.ResidualTrackingMetric =
                    TRACKER_ARRAY[_setupState->ResidualTrackingMetric];
            }
            if (ImGui::Combo("Error tracking metric",
                             &_setupState->ErrorTrackingMetric,
                             TRACKER_OPTIONS,
                             IM_ARRAYSIZE(TRACKER_OPTIONS)))
            {
                _setupState->TemporaryParameters.ErrorTrackingMetric =
                    TRACKER_ARRAY[_setupState->ErrorTrackingMetric];
            }
            if (ImGui::Combo("Smoother",
                             &_setupState->Smoother,
                             SMOOTHER_OPTIONS,
                             IM_ARRAYSIZE(SMOOTHER_OPTIONS)))
            {
                _setupState->TemporaryParameters.Smoother = SMOOTHER_ARRAY[_setupState->Smoother];
            }

            ImGui::SeparatorText("Transient simulation");

            if (ImGui::InputDouble("Time step [s]", &_setupState->TemporaryParameters.TimeStep))
            {
                _setupState->TemporaryParameters.TimeStep =
                    std::max(1e-6, _setupState->TemporaryParameters.TimeStep);
            }
            if (ImGui::InputInt("Number of time steps",
                                &_setupState->TemporaryParameters.NumberOfTimeSteps))
            {
                _setupState->TemporaryParameters.NumberOfTimeSteps =
                    std::max(1, _setupState->TemporaryParameters.NumberOfTimeSteps);
            }

            ImGui::Text("Simulated time: %.6g s",
                        parameters.NumberOfTimeSteps * parameters.TimeStep);

            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            if (ImGui::Button("OK", ImVec2(displaySize.x * 1.0f / 6.0f, 0)))
            {
                _setupState->SimulationConfig.Parameters = _setupState->TemporaryParameters;

                ImGui::CloseCurrentPopup();
            }
            ImGui::SetItemDefaultFocus();
            ImGui::SameLine();

            if (ImGui::Button("Cancel", ImVec2(-1, 0)))
            {
                _setupState->TemporaryParameters = _setupState->SimulationConfig.Parameters;
                _setupState->Smoother = (int)_setupState->SimulationConfig.Parameters.Smoother;
                _setupState->ResidualTrackingMetric =
                    (int)_setupState->SimulationConfig.Parameters.ResidualTrackingMetric;
                _setupState->ErrorTrackingMetric =
                    (int)_setupState->SimulationConfig.Parameters.ErrorTrackingMetric;

                ImGui::CloseCurrentPopup();
            }

            ImGui::EndPopup();
        }

        ImGui::Dummy(ImVec2(0.0f, 5.0f));
    }

    void SidePanel::AddMaterialPropertiesButton()
    {
        if (ImGui::Button("Material Properties", ImVec2(-1, 0)))
        {
            ImGui::OpenPopup("Modify material properties");
        }

        ImVec2 displaySize = ImGui::GetIO().DisplaySize;

        ImGui::SetNextWindowSize(ImVec2(displaySize.x * 1.0f / 3.0f, displaySize.y * 2.0f / 3.0f));

        ImGui::SetNextWindowPos(
            ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

        if (ImGui::BeginPopupModal(
                "Modify material properties", NULL, ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            ImGui::Text("Set new material properties here");
            ImGui::Text("Press Run to start a new run with them");

            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            ImGui::Separator();

            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            if (ImGui::InputDouble("Thermal conductivity [W/(m K)]",
                                   &_setupState->TemporaryMaterialProperties.ThermalConductivity))
            {
                _setupState->TemporaryMaterialProperties.ThermalConductivity =
                    std::max(1e-6, _setupState->TemporaryMaterialProperties.ThermalConductivity);
            }
            if (ImGui::InputDouble("Density [kg/m³]",
                                   &_setupState->TemporaryMaterialProperties.Density))
            {
                _setupState->TemporaryMaterialProperties.Density =
                    std::max(1e-6, _setupState->TemporaryMaterialProperties.Density);
            }
            if (ImGui::InputDouble("Specific heat capacity [J/(kg K)]",
                                   &_setupState->TemporaryMaterialProperties.SpecificHeatCapacity))
            {
                _setupState->TemporaryMaterialProperties.SpecificHeatCapacity =
                    std::max(1e-6, _setupState->TemporaryMaterialProperties.SpecificHeatCapacity);
            }
            if (ImGui::InputDouble(
                    "Internal heat generation [W/m³]",
                    &_setupState->TemporaryMaterialProperties.InternalHeatGeneration))
            {
            }

            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            if (ImGui::Button("OK", ImVec2(displaySize.x * 1.0f / 6.0f, 0)))
            {
                _setupState->SimulationConfig.MaterialProperties =
                    _setupState->TemporaryMaterialProperties;

                ImGui::CloseCurrentPopup();
            }
            ImGui::SetItemDefaultFocus();
            ImGui::SameLine();

            if (ImGui::Button("Cancel", ImVec2(-1, 0)))
            {
                _setupState->TemporaryMaterialProperties =
                    _setupState->SimulationConfig.MaterialProperties;

                ImGui::CloseCurrentPopup();
            }

            ImGui::EndPopup();
        }

        ImGui::Dummy(ImVec2(0.0f, 5.0f));
    }

    void SidePanel::AddBoundaryConditionsButton()
    {
        if (ImGui::Button("Boundary Conditions", ImVec2(-1, 0)))
        {
            ImGui::OpenPopup("Modify boundary conditions");
        }

        ImVec2 displaySize = ImGui::GetIO().DisplaySize;

        ImGui::SetNextWindowSize(ImVec2(displaySize.x * 1.0f / 3.0f, displaySize.y * 2.0f / 3.0f));

        ImGui::SetNextWindowPos(
            ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

        if (ImGui::BeginPopupModal(
                "Modify boundary conditions", NULL, ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            ImGui::Text("Set new boundary conditions here");
            ImGui::Text("Press Run to start a new run with them");

            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            ImGui::Separator();

            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            auto& boundaryConditions = _setupState->TemporaryBoundaryConditions;

            for (std::size_t i = 0; i < Core::Faces::ALL.size(); i++)
            {
                const auto face = Core::Faces::ALL[i];
                auto boundaryCondition = boundaryConditions.GetFace(face);

                ImGui::PushID((int)i);
                ImGui::SeparatorText(FACE_NAMES[i]);

                int type = (int)boundaryCondition.Type;

                if (ImGui::Combo(
                        "Type", &type, BOUNDARY_TYPE_OPTIONS, IM_ARRAYSIZE(BOUNDARY_TYPE_OPTIONS)))
                {
                    boundaryCondition.Type = (Core::BoundaryType)type;
                }

                switch (boundaryCondition.Type)
                {
                    case Core::BoundaryType::FIXED_TEMPERATURE:
                        if (ImGui::InputDouble("Temperature [K]", &boundaryCondition.Temperature))
                        {
                            boundaryCondition.Temperature =
                                std::max(0.0, boundaryCondition.Temperature);
                        }
                        break;

                    case Core::BoundaryType::HEAT_FLUX:
                        ImGui::InputDouble("Heat flux into plate [W/m²]",
                                           &boundaryCondition.HeatFlux);
                        break;

                    case Core::BoundaryType::CONVECTION:
                        if (ImGui::InputDouble("Heat transfer coefficient [W/(m² K)]",
                                               &boundaryCondition.HeatTransferCoefficient))
                        {
                            boundaryCondition.HeatTransferCoefficient =
                                std::max(0.0, boundaryCondition.HeatTransferCoefficient);
                        }
                        if (ImGui::InputDouble("Ambient temperature [K]",
                                               &boundaryCondition.AmbientTemperature))
                        {
                            boundaryCondition.AmbientTemperature =
                                std::max(0.0, boundaryCondition.AmbientTemperature);
                        }
                        break;
                }

                boundaryConditions.SetFace(face, boundaryCondition);

                ImGui::PopID();
            }

            ImGui::SeparatorText("Letters (fixed temperature)");

            for (std::size_t i = 0; i < boundaryConditions.Letters.size(); i++)
            {
                auto& letter = boundaryConditions.Letters[i];

                ImGui::PushID(100 + (int)i);

                ImGui::Checkbox("##Enabled", &letter.Enabled);
                ImGui::SameLine();
                ImGui::Text("Letter %s on the %s",
                            LETTER_NAMES[(int)letter.Letter],
                            FACE_NAMES[(int)letter.Surface]);

                if (letter.Enabled && ImGui::InputDouble("Temperature [K]", &letter.Temperature))
                {
                    letter.Temperature = std::max(0.0, letter.Temperature);
                }

                ImGui::PopID();
            }

            ImGui::Dummy(ImVec2(0.0f, 5.0f));
            ImGui::TextWrapped("A heat flux of 0 is an insulated (adiabatic) face");

            const bool isWellPosed = boundaryConditions.IsWellPosed();

            if (!isWellPosed)
                ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f),
                                   "At least one face needs a fixed temperature or convection");

            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            ImGui::BeginDisabled(!isWellPosed);

            if (ImGui::Button("OK", ImVec2(displaySize.x * 1.0f / 6.0f, 0)))
            {
                _setupState->SimulationConfig.BoundaryConditions =
                    _setupState->TemporaryBoundaryConditions;

                ImGui::CloseCurrentPopup();
            }

            ImGui::EndDisabled();
            ImGui::SetItemDefaultFocus();
            ImGui::SameLine();

            if (ImGui::Button("Cancel", ImVec2(-1, 0)))
            {
                _setupState->TemporaryBoundaryConditions =
                    _setupState->SimulationConfig.BoundaryConditions;

                ImGui::CloseCurrentPopup();
            }

            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            ImGui::EndPopup();
        }

        ImGui::Dummy(ImVec2(0.0f, 5.0f));
    }

    void SidePanel::AddInitialConditionsButton()
    {
        if (ImGui::Button("Initial Conditions", ImVec2(-1, 0)))
        {
            ImGui::OpenPopup("Modify initial conditions");
        }

        ImVec2 displaySize = ImGui::GetIO().DisplaySize;

        ImGui::SetNextWindowSize(ImVec2(displaySize.x * 1.0f / 3.0f, displaySize.y * 2.0f / 3.0f));

        ImGui::SetNextWindowPos(
            ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

        if (ImGui::BeginPopupModal(
                "Modify initial conditions", NULL, ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            ImGui::Text("Set new initial conditions here");
            ImGui::Text("Press Run to start a new run with them");

            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            ImGui::Separator();

            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            const bool transientOn = _setupState->SimulationConfig.InitialConditions.has_value();

            ImGui::BeginDisabled(!transientOn);

            if (ImGui::InputDouble("Initial temperature [K]",
                                   &_setupState->TemporaryInitialConditions.Temperature))
            {
                _setupState->TemporaryInitialConditions.Temperature =
                    std::max(0.0, _setupState->TemporaryInitialConditions.Temperature);
            }

            ImGui::EndDisabled();

            ImGui::Dummy(ImVec2(0.0f, 5.0f));
            ImGui::TextWrapped("Initial conditions are only used by transient simulations");

            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            if (ImGui::Button("OK", ImVec2(displaySize.x * 1.0f / 6.0f, 0)))
            {
                if (transientOn)
                {
                    _setupState->SimulationConfig.InitialConditions =
                        _setupState->TemporaryInitialConditions;
                }

                ImGui::CloseCurrentPopup();
            }

            ImGui::SetItemDefaultFocus();
            ImGui::SameLine();

            if (ImGui::Button("Cancel", ImVec2(-1, 0)))
            {
                const auto& initialConditions = _setupState->SimulationConfig.InitialConditions;

                if (initialConditions.has_value())
                    _setupState->TemporaryInitialConditions = initialConditions.value();

                ImGui::CloseCurrentPopup();
            }

            ImGui::EndPopup();
        }

        ImGui::Dummy(ImVec2(0.0f, 5.0f));
    }

    void SidePanel::AddRunButton()
    {
        const bool isRunning = _model->IsSimulationRunning();
        const ImVec2 size(-1, 1.4f * ImGui::GetFrameHeight());

        if (!isRunning)
        {
            Theme::PushPrimaryButton();
        }

        if (ImGui::Button(isRunning ? "Cancel" : "Run", size))
        {
            if (isRunning)
                _model->CancelSimulation();
            else
            {
                auto config = std::make_shared<HeatTransfer::SimulationRunner::SimulationConfig>(
                    _setupState->SimulationConfig);

                _model->UpdateModel(config);
            }
        }

        if (!isRunning)
        {
            Theme::PopPrimaryButton();
        }

        ImGui::Dummy(ImVec2(0.0f, 5.0f));
    }

    void SidePanel::AddStatistics()
    {
        if (ImGui::CollapsingHeader("Statistics", ImGuiTreeNodeFlags_DefaultOpen))
        {
            // For now, statistics will use big Temperature matrix, not small field vector

            auto statisticsData = _model->GetStatisticsData();

            auto durationInSeconds = statisticsData->GetDurationInSeconds();

            auto minTemperature = statisticsData->GetMinTemperature();
            auto maxTemperature = statisticsData->GetMaxTemperature();
            auto meanTemperature = statisticsData->GetMeanTemperature();

            const auto& finalError = statisticsData->GetFinalError();
            const auto& finalResidual = statisticsData->GetFinalResidual();

            const char* convergenceStatement =
                statisticsData->IsConverged()
                    ? "Convergence achieved - residual metric below required tolerance value"
                    : "Failed to converge - either stopped due to reaching max iterations "
                      "or lack of progression (low max error)";

            ImGui::Dummy(ImVec2(0.0f, 5.0f));
            ImGui::Indent(10.0f);

            ImGui::SeparatorText("Performance");
            ImGui::Text("Frame rate : %.1f FPS", ImGui::GetIO().Framerate);
            ImGui::Text("Simulation duration : %.2f seconds", durationInSeconds);

            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            ImGui::SeparatorText("Temperature statistics");
            ImGui::Text("Max Temperature  : %.2f K", maxTemperature);
            ImGui::Text("Min Temperature  : %.2f K", minTemperature);
            ImGui::Text("Mean Temperature : %.2f K", meanTemperature);

            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            ImGui::SeparatorText("Final error information");
            ImGui::Text("Number of iterations : %d", statisticsData->GetTotalIterations());
            ImGui::Text("Final max  error     : %.4g", finalError.ErrorMax);
            ImGui::Text("Final mean error     : %.4g", finalError.ErrorMean);
            ImGui::Text("Final RMS  error     : %.4g", finalError.ErrorRMS);

            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            ImGui::SeparatorText("Final residual information");
            ImGui::Text("Number of iterations : %d", statisticsData->GetTotalIterations());
            ImGui::Text("Final max  residual  : %.4g", finalResidual.ResidualMax);
            ImGui::Text("Final mean residual  : %.4g", finalResidual.ResidualMean);
            ImGui::Text("Final RMS  residual  : %.4g", finalResidual.ResidualRMS);

            ImGui::Dummy(ImVec2(0.0f, 5.0f));
            ImGui::TextWrapped("%s", convergenceStatement);

            ImGui::Unindent(10.0f);
        }
    }
}
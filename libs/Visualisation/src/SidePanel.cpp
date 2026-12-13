#include "HeatTransfer/Visualisation/SidePanel.h"

#include <exception>
#include <filesystem>
#include <format>

#include <imgui_stdlib.h>

#include "HeatTransfer/SimulationRunner/PartImporter.h"

namespace HeatTransfer::Visualisation
{
    SidePanel::SidePanel(std::shared_ptr<ConsoleLogger> logger)
        : IPanel(logger), _settingsState(std::make_shared<SettingsState>())
    {
        _settingsState->PartUnits = 0;
        _settingsState->CellsAlongLongestSide = 200;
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
            AddSettings();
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

    void SidePanel::AddSettings()
    {
        if (ImGui::CollapsingHeader("Settings", ImGuiTreeNodeFlags_DefaultOpen))
        {
            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            // Light mode check box

            ImGui::Text("Turn light mode on");

            ImGui::SameLine();

            if (ImGui::Checkbox("##Turn light mode on", &_settingsState->LightModeOn))
            {
                if (_settingsState->LightModeOn)
                    ImGui::StyleColorsLight();
                else
                    ImGui::StyleColorsDark();
            }

            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            // Font Scaling

            if (ImGui::SliderFloat(
                    "Font Scaling", &_settingsState->FontScaling, 0.5f, 2.0f, "%.2f"))
            {
                ImGui::GetStyle().FontScaleMain = _settingsState->FontScaling;
            }

            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            // Transient simulation check box

            ImGui::Text("Transient simulation");

            ImGui::SameLine();

            bool transientOn = _settingsState->SimulationConfig.InitialConditions.has_value();

            if (ImGui::Checkbox("##Transient simulation", &transientOn))
            {
                if (transientOn)
                    _settingsState->SimulationConfig.InitialConditions =
                        _settingsState->TemporaryInitialConditions;
                else
                    _settingsState->SimulationConfig.InitialConditions = std::nullopt;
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
            _settingsState->PartError.clear();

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

            ImGui::InputText("STL file path", &_settingsState->PartPath);

            ImGui::Combo(
                "Units", &_settingsState->PartUnits, UNIT_OPTIONS, IM_ARRAYSIZE(UNIT_OPTIONS));

            if (ImGui::InputInt("Cells along the longest side",
                                &_settingsState->CellsAlongLongestSide))
            {
                _settingsState->CellsAlongLongestSide =
                    std::max(3, _settingsState->CellsAlongLongestSide);
            }

            const auto& partGeometry = _settingsState->SimulationConfig.PartGeometry;

            if (partGeometry.has_value())
            {
                ImGui::Text("Loaded part: %zu triangles", partGeometry.value().size());
            }

            if (!_settingsState->PartError.empty())
            {
                ImGui::TextColored(
                    ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "%s", _settingsState->PartError.c_str());
            }

            ImGui::Dummy(ImVec2(0.0f, 5.0f));
            ImGui::TextWrapped("Boundary conditions act where the part touches the faces of the "
                               "grid. Its other surfaces are insulated");

            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            ImGui::BeginDisabled(!partGeometry.has_value());

            if (ImGui::Button("Remove part", ImVec2(-1, 0)))
            {
                _settingsState->SimulationConfig.PartGeometry = std::nullopt;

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
                _settingsState->PartPath, METRES_PER_UNIT[_settingsState->PartUnits]);

            const auto parameters = SimulationRunner::PartImporter::FitGridToPart(
                partGeometry,
                _settingsState->CellsAlongLongestSide,
                _settingsState->SimulationConfig.Parameters);

            const long long points =
                (long long)parameters.Rows * parameters.Columns * parameters.Layers;

            if (points > MAX_GRID_POINTS)
            {
                _settingsState->PartError = std::format(
                    "The grid would have {:.1f} million points, over the limit of {} million. Use "
                    "fewer cells along the longest side",
                    points / 1e6,
                    MAX_GRID_POINTS / 1'000'000);

                return false;
            }

            _settingsState->SimulationConfig.PartGeometry = partGeometry;
            _settingsState->SimulationConfig.Parameters = parameters;
            _settingsState->TemporaryParameters = parameters;

            _logger->Add(
                std::format("Imported {}: {} triangles on a grid of {} x {} x {} points, "
                            "with a spacing of {:.3g} mm",
                            std::filesystem::path(_settingsState->PartPath).filename().string(),
                            partGeometry.size(),
                            parameters.Columns,
                            parameters.Rows,
                            parameters.Layers,
                            parameters.GridSpacing * 1000.0));

            return true;
        }
        catch (const std::exception& exception)
        {
            _settingsState->PartError = exception.what();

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

            const bool hasPart = _settingsState->SimulationConfig.PartGeometry.has_value();

            ImGui::BeginDisabled(hasPart);

            if (ImGui::InputInt("Number of rows (y, width)",
                                &_settingsState->TemporaryParameters.Rows))
            {
                _settingsState->TemporaryParameters.Rows =
                    std::max(4, _settingsState->TemporaryParameters.Rows);
            }
            if (ImGui::InputInt("Number of columns (x, length)",
                                &_settingsState->TemporaryParameters.Columns))
            {
                _settingsState->TemporaryParameters.Columns =
                    std::max(4, _settingsState->TemporaryParameters.Columns);
            }
            if (ImGui::InputInt("Number of layers (z, height)",
                                &_settingsState->TemporaryParameters.Layers))
            {
                _settingsState->TemporaryParameters.Layers =
                    std::max(4, _settingsState->TemporaryParameters.Layers);
            }

            // Shown in millimetres, stored in metres
            double gridSpacingMm = _settingsState->TemporaryParameters.GridSpacing * 1000.0;

            if (ImGui::InputDouble("Grid spacing [mm]", &gridSpacingMm))
            {
                _settingsState->TemporaryParameters.GridSpacing =
                    std::max(1e-3, gridSpacingMm) / 1000.0;
            }

            ImGui::EndDisabled();

            const auto& parameters = _settingsState->TemporaryParameters;

            ImGui::Text("Plate size: %.3g x %.3g x %.3g m",
                        (parameters.Columns - 1) * parameters.GridSpacing,
                        (parameters.Rows - 1) * parameters.GridSpacing,
                        (parameters.Layers - 1) * parameters.GridSpacing);

            if (hasPart)
            {
                ImGui::Text("The grid is fitted to the part. Change it in Part Geometry");
            }

            if (ImGui::InputDouble("Residual tolerance",
                                   &_settingsState->TemporaryParameters.ResidualTolerance,
                                   0.0,
                                   0.0,
                                   "%.10f"))
            {
                _settingsState->TemporaryParameters.ResidualTolerance =
                    std::max(1e-10, _settingsState->TemporaryParameters.ResidualTolerance);
            }
            if (ImGui::InputDouble("Error tolerance",
                                   &_settingsState->TemporaryParameters.ErrorTolerance,
                                   0.0,
                                   0.0,
                                   "%.10f"))
            {
                _settingsState->TemporaryParameters.ErrorTolerance =
                    std::max(1e-10, _settingsState->TemporaryParameters.ErrorTolerance);
            }
            if (ImGui::InputDouble("Relaxation factor",
                                   &_settingsState->TemporaryParameters.RelaxationFactor))
            {
                _settingsState->TemporaryParameters.RelaxationFactor =
                    std::clamp(_settingsState->TemporaryParameters.RelaxationFactor, 0.01, 1.99);
            }
            if (ImGui::InputInt("Max iterations",
                                &_settingsState->TemporaryParameters.MaxIterations))
            {
                _settingsState->TemporaryParameters.MaxIterations =
                    std::max(1, _settingsState->TemporaryParameters.MaxIterations);
            }
            if (ImGui::Combo("Residual tracking metric",
                             &_settingsState->ResidualTrackingMetric,
                             TRACKER_OPTIONS,
                             IM_ARRAYSIZE(TRACKER_OPTIONS)))
            {
                _settingsState->TemporaryParameters.ResidualTrackingMetric =
                    TRACKER_ARRAY[_settingsState->ResidualTrackingMetric];
            }
            if (ImGui::Combo("Error tracking metric",
                             &_settingsState->ErrorTrackingMetric,
                             TRACKER_OPTIONS,
                             IM_ARRAYSIZE(TRACKER_OPTIONS)))
            {
                _settingsState->TemporaryParameters.ErrorTrackingMetric =
                    TRACKER_ARRAY[_settingsState->ErrorTrackingMetric];
            }
            if (ImGui::Combo("Smoother",
                             &_settingsState->Smoother,
                             SMOOTHER_OPTIONS,
                             IM_ARRAYSIZE(SMOOTHER_OPTIONS)))
            {
                _settingsState->TemporaryParameters.Smoother =
                    SMOOTHER_ARRAY[_settingsState->Smoother];
            }

            ImGui::SeparatorText("Transient simulation");

            if (ImGui::InputDouble("Time step [s]", &_settingsState->TemporaryParameters.TimeStep))
            {
                _settingsState->TemporaryParameters.TimeStep =
                    std::max(1e-6, _settingsState->TemporaryParameters.TimeStep);
            }
            if (ImGui::InputInt("Number of time steps",
                                &_settingsState->TemporaryParameters.NumberOfTimeSteps))
            {
                _settingsState->TemporaryParameters.NumberOfTimeSteps =
                    std::max(1, _settingsState->TemporaryParameters.NumberOfTimeSteps);
            }

            ImGui::Text("Simulated time: %.6g s",
                        parameters.NumberOfTimeSteps * parameters.TimeStep);

            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            if (ImGui::Button("OK", ImVec2(displaySize.x * 1.0f / 6.0f, 0)))
            {
                _settingsState->SimulationConfig.Parameters = _settingsState->TemporaryParameters;

                ImGui::CloseCurrentPopup();
            }
            ImGui::SetItemDefaultFocus();
            ImGui::SameLine();

            if (ImGui::Button("Cancel", ImVec2(-1, 0)))
            {
                _settingsState->TemporaryParameters = _settingsState->SimulationConfig.Parameters;
                _settingsState->Smoother =
                    (int)_settingsState->SimulationConfig.Parameters.Smoother;
                _settingsState->ResidualTrackingMetric =
                    (int)_settingsState->SimulationConfig.Parameters.ResidualTrackingMetric;
                _settingsState->ErrorTrackingMetric =
                    (int)_settingsState->SimulationConfig.Parameters.ErrorTrackingMetric;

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

            if (ImGui::InputDouble(
                    "Thermal conductivity [W/(m K)]",
                    &_settingsState->TemporaryMaterialProperties.ThermalConductivity))
            {
                _settingsState->TemporaryMaterialProperties.ThermalConductivity =
                    std::max(1e-6, _settingsState->TemporaryMaterialProperties.ThermalConductivity);
            }
            if (ImGui::InputDouble("Density [kg/m³]",
                                   &_settingsState->TemporaryMaterialProperties.Density))
            {
                _settingsState->TemporaryMaterialProperties.Density =
                    std::max(1e-6, _settingsState->TemporaryMaterialProperties.Density);
            }
            if (ImGui::InputDouble(
                    "Specific heat capacity [J/(kg K)]",
                    &_settingsState->TemporaryMaterialProperties.SpecificHeatCapacity))
            {
                _settingsState->TemporaryMaterialProperties.SpecificHeatCapacity = std::max(
                    1e-6, _settingsState->TemporaryMaterialProperties.SpecificHeatCapacity);
            }
            if (ImGui::InputDouble(
                    "Internal heat generation [W/m³]",
                    &_settingsState->TemporaryMaterialProperties.InternalHeatGeneration))
            {
            }

            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            if (ImGui::Button("OK", ImVec2(displaySize.x * 1.0f / 6.0f, 0)))
            {
                _settingsState->SimulationConfig.MaterialProperties =
                    _settingsState->TemporaryMaterialProperties;

                ImGui::CloseCurrentPopup();
            }
            ImGui::SetItemDefaultFocus();
            ImGui::SameLine();

            if (ImGui::Button("Cancel", ImVec2(-1, 0)))
            {
                _settingsState->TemporaryMaterialProperties =
                    _settingsState->SimulationConfig.MaterialProperties;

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

            auto& boundaryConditions = _settingsState->TemporaryBoundaryConditions;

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
                _settingsState->SimulationConfig.BoundaryConditions =
                    _settingsState->TemporaryBoundaryConditions;

                ImGui::CloseCurrentPopup();
            }

            ImGui::EndDisabled();
            ImGui::SetItemDefaultFocus();
            ImGui::SameLine();

            if (ImGui::Button("Cancel", ImVec2(-1, 0)))
            {
                _settingsState->TemporaryBoundaryConditions =
                    _settingsState->SimulationConfig.BoundaryConditions;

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

            const bool transientOn = _settingsState->SimulationConfig.InitialConditions.has_value();

            ImGui::BeginDisabled(!transientOn);

            if (ImGui::InputDouble("Initial temperature [K]",
                                   &_settingsState->TemporaryInitialConditions.Temperature))
            {
                _settingsState->TemporaryInitialConditions.Temperature =
                    std::max(0.0, _settingsState->TemporaryInitialConditions.Temperature);
            }

            ImGui::EndDisabled();

            ImGui::Dummy(ImVec2(0.0f, 5.0f));
            ImGui::TextWrapped("Initial conditions are only used by transient simulations");

            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            if (ImGui::Button("OK", ImVec2(displaySize.x * 1.0f / 6.0f, 0)))
            {
                if (transientOn)
                {
                    _settingsState->SimulationConfig.InitialConditions =
                        _settingsState->TemporaryInitialConditions;
                }

                ImGui::CloseCurrentPopup();
            }

            ImGui::SetItemDefaultFocus();
            ImGui::SameLine();

            if (ImGui::Button("Cancel", ImVec2(-1, 0)))
            {
                const auto& initialConditions = _settingsState->SimulationConfig.InitialConditions;

                if (initialConditions.has_value())
                    _settingsState->TemporaryInitialConditions = initialConditions.value();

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

        if (ImGui::Button(isRunning ? "Cancel" : "Run", size))
        {
            if (isRunning)
                _model->CancelSimulation();
            else
            {
                auto config = std::make_shared<HeatTransfer::SimulationRunner::SimulationConfig>(
                    _settingsState->SimulationConfig);

                _model->UpdateModel(config);
            }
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
            ImGui::Text("FPS : %.1f FPS", ImGui::GetIO().Framerate);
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

            float bottomPadding = 80.0f;
            ImGui::Dummy(ImVec2(0.0f, ImGui::GetContentRegionAvail().y - bottomPadding));
            ImGui::TextWrapped("Note: Error refers to the per-iteration temperature change (update "
                               "difference) for brevity");

            ImGui::Unindent(10.0f);
        }
    }
}
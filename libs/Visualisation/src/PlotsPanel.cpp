#include "HeatTransfer/Visualisation/PlotsPanel.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <string>
#include <vector>

#include <tracy/Tracy.hpp>

#include "HeatTransfer/Visualisation/OutlinePlotter.h"
#include "HeatTransfer/Visualisation/Slicer.h"
#include "HeatTransfer/Visualisation/Theme.h"

namespace HeatTransfer::Visualisation
{
    PlotsPanel::PlotsPanel(std::shared_ptr<ConsoleLogger> logger,
                           std::shared_ptr<SetupState> setupState)
        : IPanel(logger)
        , _setupState(setupState)
        , _partTab(std::make_shared<PartTab>(logger, setupState))
        , _volumeViewState(std::make_shared<VolumeViewState>())
        , _temperatureVolumeMeshCache(std::make_shared<VolumeMeshCache>())
        , _residualVolumeMeshCache(std::make_shared<VolumeMeshCache>())
        , _convergencePlotsState(std::make_shared<ConvergencePlotsState>(
              ConvergencePlotsState{.Metric = ConvergenceMetric::RESIDUAL}))
    {
    }

    void PlotsPanel::Render(std::shared_ptr<RendererModel> model)
    {
        _model = model;
        ResetViewsIfNeeded();
        ShowPlotsWindow();
    }

    void PlotsPanel::ResetViewsIfNeeded()
    {
        const auto data = _model->GetRenderFrameData();

        if (_shownRenderFrameData == data)
            return;

        _shownRenderFrameData = data;

        _convergencePlotsState->ResetZoom = true;

        const auto config = _model->GetSimulationConfig();

        if (_shownSimulationConfig == config)
            return;

        _shownSimulationConfig = config;
        _shownPartData = std::make_shared<PartData>(config->PartGeometry, SHARP_EDGE_ANGLE_DEGREES);

        _volumeViewState->ResetZoom = true;
    }

    void PlotsPanel::ShowPlotsWindow()
    {
        ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse;
        ImVec2 displaySize = ImGui::GetIO().DisplaySize;

        ImGui::SetNextWindowSize(ImVec2(displaySize.x * 4.0f / 5.0f, displaySize.y * 3.0f / 4.0f));
        ImGui::SetNextWindowPos(ImVec2(displaySize.x / 5.0f, 0));

        ImGui::Begin("Plots", nullptr, windowFlags);
        {
            ImGui::Dummy(ImVec2(0.0f, 10.0f));
            if (ImGui::BeginTabBar("Plot Tabs"))
            {
                const bool isStartup = ImGui::IsWindowAppearing();

                const auto partTabFlags = _setupState->PartChanged && !isStartup
                                              ? ImGuiTabItemFlags_SetSelected
                                              : ImGuiTabItemFlags_None;
                const auto temperatureTabFlags =
                    isStartup ? ImGuiTabItemFlags_SetSelected : ImGuiTabItemFlags_None;

                _partTab->UpdatePartData();

                if (ImGui::BeginTabItem("Part", nullptr, partTabFlags))
                {
                    _partTab->Render();

                    ImGui::EndTabItem();
                }

                if (ImGui::BeginTabItem("Temperature", nullptr, temperatureTabFlags))
                {
                    CreateVolumeView(PlotField::TEMPERATURE);

                    ImGui::EndTabItem();
                }

                if (ImGui::BeginTabItem("Residual"))
                {
                    CreateVolumeView(PlotField::RESIDUAL);

                    ImGui::EndTabItem();
                }

                if (ImGui::BeginTabItem("Convergence"))
                {
                    CreateConvergencePlots(*_convergencePlotsState);

                    ImGui::EndTabItem();
                }
                ImGui::EndTabBar();
            }
        }
        ImGui::End();
    }

    void PlotsPanel::CreateVolumeView(PlotField field)
    {
        auto data = _model->GetRenderFrameData();
        auto config = _model->GetSimulationConfig();
        auto& state = *_volumeViewState;

        const bool isResidual = field == PlotField::RESIDUAL;
        auto& meshCache = isResidual ? *_residualVolumeMeshCache : *_temperatureVolumeMeshCache;
        const auto& fieldValues = data->GetField(field);
        const char* valueLabel = isResidual ? "Residual" : "Temperature [K]";
        int& colorMap = isResidual ? state.ResidualColorMap : state.TemperatureColorMap;
        const float itemWidth = ImGui::GetFontSize() * Theme::TOOLBAR_ITEM_WIDTH_EMS;
        const float groupSpacing = ImGui::GetFontSize() * Theme::TOOLBAR_GROUP_SPACING_EMS;

        if (ImGui::Button("Reset view"))
        {
            state.ResetZoom = true;
        }

        ImGui::SameLine(0.0f, groupSpacing);
        ImGui::TextUnformatted("View scale");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(itemWidth);

        ImGui::SliderFloat("##View scale", &state.ViewScale, 0.5f, 5.0f, "%.2f");

        ImGui::SameLine(0.0f, groupSpacing);
        ImGui::TextUnformatted("Colour map");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(itemWidth);

        ImGui::Combo("##Colour map", &colorMap, COLOR_MAP_OPTIONS, IM_ARRAYSIZE(COLOR_MAP_OPTIONS));

        ImGui::SameLine(0.0f, groupSpacing);
        ImGui::Checkbox("Show lines", &state.ShowLines);

        ImGui::SameLine(0.0f, groupSpacing);
        ImGui::Checkbox("Show surface", &state.ShowSurface);

        // One checkbox and slider per slicing plane, disabled while the surface hides the slices

        ImGui::BeginDisabled(state.ShowSurface);

        for (int axis = 0; axis < 3; axis++)
        {
            ImGui::PushID(axis);

            if (axis > 0)
                ImGui::SameLine(0.0f, groupSpacing);

            ImGui::Checkbox(PLANE_LABELS[axis], &state.ShowPlane[axis]);
            ImGui::SameLine();

            int index = Slicer::ClampIndex(fieldValues, (SliceAxis)axis, state.PlaneIndex[axis]);
            const auto position =
                std::format("{:.1f} mm", index * config->Parameters.GridSpacing * 1000.0);

            ImGui::SetNextItemWidth(itemWidth);

            if (ImGui::SliderInt("##Index",
                                 &index,
                                 0,
                                 Slicer::AxisSize(fieldValues, (SliceAxis)axis) - 1,
                                 position.c_str()))
            {
                state.PlaneIndex[axis] = index;
            }

            ImGui::PopID();
        }

        ImGui::EndDisabled();

        CreateTimeStepSlider();

        meshCache.Update(data, config, field, state); // Only updates when needed

        // Create mesh plot

        const double xMax = std::max(1.0, (double)Slicer::AxisSize(fieldValues, SliceAxis::X) - 1);
        const double yMax = std::max(1.0, (double)Slicer::AxisSize(fieldValues, SliceAxis::Y) - 1);
        const double zMax = std::max(1.0, (double)Slicer::AxisSize(fieldValues, SliceAxis::Z) - 1);

        ImPlot3D::PushColormap(colorMap);
        ImPlot3D::PushStyleVar(ImPlot3DStyleVar_ViewScaleFactor, state.ViewScale);

        auto plotWindowWidth = ImGui::GetWindowSize().x;

        if (ImPlot3D::BeginPlot("## Volume",
                                ImVec2(plotWindowWidth * 0.93, -1),
                                ImPlot3DFlags_NoPan | ImPlot3DFlags_NoZoom | ImPlot3DFlags_NoClip))
        {
            SetupVolumeAxes(xMax, yMax, zMax, config->Parameters.GridSpacing, state.ResetZoom);

            state.ResetZoom = false;

            // Back-face culling. ImPlot3D has no depth buffer, it draws triangles sorted by the
            // depth of their centre, which gets the order wrong where a hidden face meets a
            // visible one. A face is visible when its outward normal points towards the camera,
            // i.e. has a positive depth after the plot rotation

            const auto& rotation = ImPlot3D::GetCurrentPlot()->Rotation;

            auto partMesh = meshCache.GetPartMesh().BuildFrontFaces(rotation);
            PlotMesh("##Part", partMesh);

            if (state.ShowSurface && state.ShowLines)
            {
                OutlinePlotter::Plot(*_shownPartData, config->Parameters.GridSpacing);
            }

            // Empty when the surface is shown
            PlotMesh("##Slices", meshCache.GetSliceMesh());

            ImPlot3D::EndPlot();
        }

        ImPlot3D::PopStyleVar();
        ImPlot3D::PopColormap();

        // Create color bar

        ImGui::SameLine();
        ImPlot::PushColormap(colorMap);

        ImPlot::ColormapScale(
            valueLabel, data->GetFieldMin(field), data->GetFieldMax(field), ImVec2(-1, -1));

        ImPlot::PopColormap();
    }

    void PlotsPanel::CreateTimeStepSlider()
    {
        // Only for transient results

        auto data = _model->GetRenderFrameData();
        const int numberOfTimeSteps = data->GetNumberOfTimeSteps();

        if (numberOfTimeSteps == 0)
            return;

        int timeStep = data->GetTimeStep();

        ImGui::SameLine(0.0f, ImGui::GetFontSize() * Theme::TOOLBAR_GROUP_SPACING_EMS);
        ImGui::TextUnformatted("Time step");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * TIME_STEP_SLIDER_WIDTH_EMS);

        if (ImGui::SliderInt("##Time step", &timeStep, 0, numberOfTimeSteps))
        {
            data->SetTimeStep(timeStep);
        }

        ImGui::SameLine();
        ImGui::Text("Time: %.6g s",
                    data->GetTimeStep() * _model->GetSimulationConfig()->Parameters.TimeStep);
    }

    void PlotsPanel::SetupVolumeAxes(
        double xMax, double yMax, double zMax, double gridSpacing, bool resetZoom)
    {
        const double longest = std::max({xMax, yMax, zMax});

        ImPlot3D::SetupAxes("Length [mm]", "Width [mm]", "Height [mm]");
        SetupLengthAxisTicks(ImAxis3D_X, xMax, gridSpacing);
        SetupLengthAxisTicks(ImAxis3D_Y, yMax, gridSpacing);
        SetupLengthAxisTicks(ImAxis3D_Z, zMax, gridSpacing);

        ImPlot3D::SetupAxesLimits(0.0, xMax, 0.0, yMax, 0.0, zMax, ImPlot3DCond_Always);
        ImPlot3D::SetupBoxRotation(
            30, -45, true, resetZoom ? ImPlot3DCond_Always : ImPlot3DCond_Once);

        ImPlot3D::SetupBoxScale(xMax / longest, yMax / longest, zMax / longest);
    }

    void PlotsPanel::SetupLengthAxisTicks(ImAxis3D axis, double maxPoint, double gridSpacing)
    {
        // Ticks at round millimetre values on an axis whose coordinates are grid points

        const double lengthMm = maxPoint * gridSpacing * 1000.0;

        if (lengthMm <= 0.0)
            return;

        // About 5 ticks with a step of 1, 2 or 5 times a power of ten
        const double step = ComputeTickStep(lengthMm / 5.0);

        std::vector<double> positions;
        std::vector<std::string> labels;

        for (double tickMm = 0.0; tickMm <= lengthMm + 1e-9 * lengthMm; tickMm += step)
        {
            positions.push_back(tickMm / (gridSpacing * 1000.0));
            labels.push_back(std::format("{:g}", tickMm));
        }

        std::vector<const char*> labelPointers;

        for (const auto& label : labels)
            labelPointers.push_back(label.c_str());

        ImPlot3D::SetupAxisTicks(
            axis, positions.data(), (int)positions.size(), labelPointers.data());
    }

    double PlotsPanel::ComputeTickStep(double rawStep)
    {
        const double magnitude = std::pow(10.0, std::floor(std::log10(rawStep)));
        const double normalised = rawStep / magnitude;

        return (normalised < 1.5   ? 1.0
                : normalised < 3.5 ? 2.0
                : normalised < 7.5 ? 5.0
                                   : 10.0) *
               magnitude;
    }

    void PlotsPanel::PlotMesh(const char* label, VolumeMesh& mesh)
    {
        if (mesh.IsEmpty())
            return;

        ImPlot3DSpec spec;
        spec.FillAlpha = 1.0f;
        spec.FillColors = mesh.GetColours().data();
        spec.Marker = ImPlot3DMarker_None;
        spec.Flags = ImPlot3DMeshFlags_NoLegend | ImPlot3DMeshFlags_NoLines;

        ImPlot3D::PlotMesh(label,
                           mesh.GetXs().data(),
                           mesh.GetYs().data(),
                           mesh.GetZs().data(),
                           mesh.GetIndices().data(),
                           (int)mesh.GetXs().size(),
                           (int)mesh.GetIndices().size(),
                           spec);
    }

    void PlotsPanel::CreateConvergencePlots(ConvergencePlotsState& state)
    {
        using enum Core::TrackingMetric;

        auto plotData = _model->GetRenderFrameData();

        // Reset zoom

        if (ImGui::Button("Reset zoom"))
        {
            state.ResetZoom = true;
        }

        ImGui::SameLine();
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x * 0.25f);

        int metric = (int)state.Metric;

        if (ImGui::Combo("Metric",
                         &metric,
                         CONVERGENCE_METRIC_OPTIONS,
                         IM_ARRAYSIZE(CONVERGENCE_METRIC_OPTIONS)))
        {
            state.Metric = (ConvergenceMetric)metric;
            state.ResetZoom = true;
        }

        const bool isResidual = state.Metric == ConvergenceMetric::RESIDUAL;

        const auto& iterations = plotData->GetIterations().Values;
        const auto& maxValues = plotData->GetConvergence(state.Metric, MAX).Values;
        const auto& meanValues = plotData->GetConvergence(state.Metric, MEAN).Values;
        const auto& rmsValues = plotData->GetConvergence(state.Metric, RMS).Values;

        // Print history button

        ImGui::SameLine();

        if (ImGui::Button(isResidual ? "Print residual history" : "Print error history"))
        {
            _logger->AddSpace();
            _logger->Add(isResidual ? "================ Residuals ================"
                                    : "================ Errors ================");
            _logger->AddSpace();

            for (auto i = 0u; i < iterations.size(); i++)
            {
                _logger->Add(std::format("Iter {:4}  |  Max {:.4e}  |  Mean {:.4e}  |  RMS {:.4e}",
                                         (int)iterations[i],
                                         maxValues[i],
                                         meanValues[i],
                                         rmsValues[i]));
            }

            _logger->AddSpace();
            _logger->Add("========================================");
            _logger->AddSpace();
        }

        // Create line plot

        CreateConvergencePlot(state);

        state.ResetZoom = false;
    }

    void PlotsPanel::CreateConvergencePlot(const ConvergencePlotsState& state)
    {
        using enum Core::TrackingMetric;

        auto plotData = _model->GetRenderFrameData();
        const auto& parameters = _model->GetSimulationConfig()->Parameters;

        const bool isResidual = state.Metric == ConvergenceMetric::RESIDUAL;
        const char* metricLabel = isResidual ? "Residual" : "Error";
        const double tolerance =
            isResidual ? parameters.ResidualTolerance : parameters.ErrorTolerance;

        const auto& iterations = plotData->GetIterations();
        const auto& maxSeries = plotData->GetConvergence(state.Metric, MAX);
        const auto& meanSeries = plotData->GetConvergence(state.Metric, MEAN);
        const auto& rmsSeries = plotData->GetConvergence(state.Metric, RMS);

        const auto title = std::format("{}s against iterations", metricLabel);

        if (ImPlot::BeginPlot(title.c_str(), ImVec2(-1, -1)))
        {
            ImPlot::SetupAxes("Iterations", metricLabel);
            SetupIterationAxisTicks(iterations);

            if (state.ResetZoom)
            {
                const double yMin =
                    std::min({maxSeries.Min, meanSeries.Min, rmsSeries.Min, tolerance});
                const double yMax =
                    std::max({maxSeries.Max, meanSeries.Max, rmsSeries.Max, tolerance});

                ImPlot::SetupAxisLimits(
                    ImAxis_X1, iterations.Min, iterations.Max, ImPlotCond_Always);
                ImPlot::SetupAxisLimits(
                    ImAxis_Y1, yMin / LOG_AXIS_MARGIN, yMax * LOG_AXIS_MARGIN, ImPlotCond_Always);
            }

            ImPlot::SetupAxisScale(ImAxis_Y1, ImPlotScale_Log10);
            ImPlot::SetupLegend(ImPlotLocation_NorthEast);

            PlotConvergenceLine("Max", iterations, maxSeries);
            PlotConvergenceLine("Mean", iterations, meanSeries);
            PlotConvergenceLine("RMS", iterations, rmsSeries);
            PlotToleranceLine(tolerance);

            ImPlot::EndPlot();
        }
    }

    void PlotsPanel::SetupIterationAxisTicks(const PlotSeries& iterations)
    {
        const double step =
            ComputeTickStep(std::max(1.0, (iterations.Max - iterations.Min) / 10.0));

        std::vector<double> positions;

        for (double tick = std::ceil(iterations.Min / step) * step; tick <= iterations.Max;
             tick += step)
        {
            positions.push_back(tick);
        }

        ImPlot::SetupAxisTicks(ImAxis_X1, positions.data(), (int)positions.size());
    }

    void PlotsPanel::PlotConvergenceLine(const char* label,
                                         const PlotSeries& iterations,
                                         const PlotSeries& series)
    {
        const ImPlotSpec lineSpec(ImPlotProp_LineWeight, 3.0f);

        ImPlot::PlotLine(label,
                         iterations.Values.data(),
                         series.Values.data(),
                         (int)iterations.Values.size(),
                         lineSpec);
    }

    void PlotsPanel::PlotToleranceLine(double tolerance)
    {
        const ImPlotSpec toleranceSpec(ImPlotProp_LineColor,
                                       TOLERANCE_COLOUR,
                                       ImPlotProp_LineWeight,
                                       2.0f,
                                       ImPlotProp_Flags,
                                       ImPlotInfLinesFlags_Horizontal);

        ImPlot::PlotInfLines("Tolerance", &tolerance, 1, toleranceSpec);
    }
}

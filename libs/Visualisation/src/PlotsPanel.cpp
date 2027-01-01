#include "HeatTransfer/Visualisation/PlotsPanel.h"

#include <algorithm>
#include <format>
#include <string>

#include <tracy/Tracy.hpp>

#include "HeatTransfer/Visualisation/MeshPlotter.h"
#include "HeatTransfer/Visualisation/OutlinePlotter.h"
#include "HeatTransfer/Visualisation/PlotAxes.h"
#include "HeatTransfer/Visualisation/Slicer.h"
#include "HeatTransfer/Visualisation/Theme.h"
#include "HeatTransfer/Visualisation/ViewControls.h"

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
        ResetViewsIfRequested();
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

    void PlotsPanel::ResetViewsIfRequested()
    {
        if (!_setupState->ResetViewsRequested)
            return;

        _volumeViewState->ResetZoom = true;
        _convergencePlotsState->ResetZoom = true;
        _partTab->ResetView();

        _setupState->ResetViewsRequested = false;
    }

    void PlotsPanel::ShowPlotsWindow()
    {
        ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse;
        ImVec2 workAreaPosition = ImGui::GetMainViewport()->WorkPos;
        ImVec2 workAreaSize = ImGui::GetMainViewport()->WorkSize;

        ImGui::SetNextWindowSize(
            ImVec2(workAreaSize.x * 4.0f / 5.0f, workAreaSize.y * 3.0f / 4.0f));
        ImGui::SetNextWindowPos(
            ImVec2(workAreaPosition.x + workAreaSize.x / 5.0f, workAreaPosition.y));

        ImGui::Begin("Results", nullptr, windowFlags);
        {
            ImGui::Dummy(ImVec2(0.0f, 10.0f));
            CreatePlotTabs();
        }
        ImGui::End();
    }

    void PlotsPanel::CreatePlotTabs()
    {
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

    void PlotsPanel::CreateVolumeView(PlotField field)
    {
        auto data = _model->GetRenderFrameData();
        auto config = _model->GetSimulationConfig();
        auto& state = *_volumeViewState;

        const bool isResidual = field == PlotField::RESIDUAL;
        auto& meshCache = isResidual ? *_residualVolumeMeshCache : *_temperatureVolumeMeshCache;
        int& colorMap = isResidual ? state.ResidualColorMap : state.TemperatureColorMap;

        CreateDisplayControls(colorMap);
        CreateSliceControls(field);
        CreateTimeStepSlider();

        meshCache.Update(data, config, field, state); // Only updates when needed

        CreateVolumePlot(field, meshCache, colorMap);

        CreateColourBar(field, colorMap);
    }

    void PlotsPanel::CreateDisplayControls(int& colorMap)
    {
        auto& state = *_volumeViewState;

        const float itemWidth = ImGui::GetFontSize() * Theme::TOOLBAR_ITEM_WIDTH_EMS;
        const float groupSpacing = ImGui::GetFontSize() * Theme::TOOLBAR_GROUP_SPACING_EMS;

        ViewControls::Create(state.ResetZoom, state.ViewScale);

        ImGui::SameLine(0.0f, groupSpacing);
        ImGui::TextUnformatted("Colour map");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(itemWidth);

        ImGui::Combo("##Colour map", &colorMap, COLOR_MAP_OPTIONS, IM_ARRAYSIZE(COLOR_MAP_OPTIONS));

        ImGui::SameLine(0.0f, groupSpacing);
        ImGui::Checkbox("Show lines", &state.ShowLines);

        ImGui::SameLine(0.0f, groupSpacing);
        ImGui::Checkbox("Show surface", &state.ShowSurface);
    }

    void PlotsPanel::CreateSliceControls(PlotField field)
    {
        // One checkbox and slider per slicing plane, disabled while the surface hides the slices

        const float groupSpacing = ImGui::GetFontSize() * Theme::TOOLBAR_GROUP_SPACING_EMS;

        ImGui::BeginDisabled(_volumeViewState->ShowSurface);

        for (int axis = 0; axis < 3; axis++)
        {
            ImGui::PushID(axis);

            if (axis > 0)
                ImGui::SameLine(0.0f, groupSpacing);

            CreateSliceControl(field, axis);

            ImGui::PopID();
        }

        ImGui::EndDisabled();
    }

    void PlotsPanel::CreateSliceControl(PlotField field, int axis)
    {
        auto data = _model->GetRenderFrameData();
        auto config = _model->GetSimulationConfig();
        auto& state = *_volumeViewState;

        const auto& fieldValues = data->GetField(field);

        ImGui::Checkbox(PLANE_LABELS[axis], &state.ShowPlane[axis]);
        ImGui::SameLine();

        int index = Slicer::ClampIndex(fieldValues, (SliceAxis)axis, state.PlaneIndex[axis]);
        const auto position =
            std::format("{:.1f} mm", index * config->Parameters.GridSpacing * 1000.0);

        ImGui::SetNextItemWidth(ImGui::GetFontSize() * Theme::TOOLBAR_ITEM_WIDTH_EMS);

        if (ImGui::SliderInt("##Index",
                             &index,
                             0,
                             Slicer::AxisSize(fieldValues, (SliceAxis)axis) - 1,
                             position.c_str()))
        {
            state.PlaneIndex[axis] = index;
        }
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

    void PlotsPanel::CreateVolumePlot(PlotField field, VolumeMeshCache& meshCache, int colorMap)
    {
        auto data = _model->GetRenderFrameData();
        auto config = _model->GetSimulationConfig();
        auto& state = *_volumeViewState;

        const auto& fieldValues = data->GetField(field);

        const double xMax = std::max(1.0, (double)Slicer::AxisSize(fieldValues, SliceAxis::X) - 1);
        const double yMax = std::max(1.0, (double)Slicer::AxisSize(fieldValues, SliceAxis::Y) - 1);
        const double zMax = std::max(1.0, (double)Slicer::AxisSize(fieldValues, SliceAxis::Z) - 1);

        ImPlot3D::PushColormap(colorMap);
        ImPlot3D::PushStyleVar(ImPlot3DStyleVar_ViewScaleFactor, state.ViewScale);

        auto plotWindowWidth = ImGui::GetWindowSize().x;

        if (ImPlot3D::BeginPlot("## Volume",
                                ImVec2(plotWindowWidth * 0.93f, -1),
                                ImPlot3DFlags_NoPan | ImPlot3DFlags_NoZoom | ImPlot3DFlags_NoClip))
        {
            PlotAxes::SetupVolumeAxes(
                xMax, yMax, zMax, config->Parameters.GridSpacing, state.ResetZoom);

            state.ResetZoom = false;

            PlotVolumeMeshes(meshCache);

            ImPlot3D::EndPlot();
        }

        ImPlot3D::PopStyleVar();
        ImPlot3D::PopColormap();
    }

    void PlotsPanel::PlotVolumeMeshes(VolumeMeshCache& meshCache)
    {
        // Back-face culling. ImPlot3D has no depth buffer, it draws triangles sorted by the
        // depth of their centre, which gets the order wrong where a hidden face meets a
        // visible one. A face is visible when its outward normal points towards the camera,
        // i.e. has a positive depth after the plot rotation

        auto config = _model->GetSimulationConfig();
        auto& state = *_volumeViewState;

        const auto& rotation = ImPlot3D::GetCurrentPlot()->Rotation;

        auto partMesh = meshCache.GetPartMesh().BuildFrontFaces(rotation);
        MeshPlotter::Plot("##Part", partMesh);

        if (state.ShowSurface && state.ShowLines)
        {
            OutlinePlotter::Plot(*_shownPartData, config->Parameters.GridSpacing);
        }

        // Empty when the surface is shown
        MeshPlotter::Plot("##Slices", meshCache.GetSliceMesh());
    }

    void PlotsPanel::CreateColourBar(PlotField field, int colorMap)
    {
        auto data = _model->GetRenderFrameData();

        const char* valueLabel =
            field == PlotField::RESIDUAL ? "log10(Residual)" : "Temperature [K]";

        ImGui::SameLine();
        ImPlot::PushColormap(colorMap);

        ImPlot::ColormapScale(
            valueLabel, data->GetFieldMin(field), data->GetFieldMax(field), ImVec2(-1, -1));

        ImPlot::PopColormap();
    }

    void PlotsPanel::CreateConvergencePlots(ConvergencePlotsState& state)
    {
        // Reset zoom

        if (ImGui::Button("Reset zoom"))
        {
            state.ResetZoom = true;
        }

        ImGui::SameLine();
        CreateMetricCombo(state);

        // Print history button

        ImGui::SameLine();

        const bool isResidual = state.Metric == ConvergenceMetric::RESIDUAL;

        if (ImGui::Button(isResidual ? "Print residual history" : "Print error history"))
        {
            PrintConvergenceHistory(state.Metric);
        }

        // Create line plot

        CreateConvergencePlot(state);

        state.ResetZoom = false;
    }

    void PlotsPanel::CreateMetricCombo(ConvergencePlotsState& state)
    {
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
    }

    void PlotsPanel::PrintConvergenceHistory(ConvergenceMetric metric)
    {
        using enum Core::TrackingMetric;

        auto data = _model->GetRenderFrameData();

        const bool isResidual = metric == ConvergenceMetric::RESIDUAL;

        const auto& iterations = data->GetIterations().Values;
        const auto& maxValues = data->GetConvergence(metric, MAX).Values;
        const auto& meanValues = data->GetConvergence(metric, MEAN).Values;
        const auto& rmsValues = data->GetConvergence(metric, RMS).Values;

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

    void PlotsPanel::CreateConvergencePlot(const ConvergencePlotsState& state)
    {
        using enum Core::TrackingMetric;

        auto data = _model->GetRenderFrameData();
        const auto& parameters = _model->GetSimulationConfig()->Parameters;

        const bool isResidual = state.Metric == ConvergenceMetric::RESIDUAL;
        const char* metricLabel = isResidual ? "Residual" : "Error";
        const double tolerance =
            isResidual ? parameters.ResidualTolerance : parameters.ErrorTolerance;

        const auto& iterations = data->GetIterations();
        const auto& maxSeries = data->GetConvergence(state.Metric, MAX);
        const auto& meanSeries = data->GetConvergence(state.Metric, MEAN);
        const auto& rmsSeries = data->GetConvergence(state.Metric, RMS);

        const auto title = std::format("{}s against iterations", metricLabel);

        if (ImPlot::BeginPlot(title.c_str(), ImVec2(-1, -1)))
        {
            ImPlot::SetupAxes("Iterations", metricLabel);
            PlotAxes::SetupIterationAxisTicks(iterations);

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

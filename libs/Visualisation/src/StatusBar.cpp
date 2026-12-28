#include "HeatTransfer/Visualisation/StatusBar.h"

#include <format>

#include <imgui_internal.h>

namespace HeatTransfer::Visualisation
{
    StatusBar::StatusBar(std::shared_ptr<ConsoleLogger> logger,
                         std::shared_ptr<SetupState> setupState)
        : IPanel(logger), _setupState(setupState)
    {
    }

    void StatusBar::Render(std::shared_ptr<RendererModel> model)
    {
        _model = model;
        ShowStatusBar();
    }

    void StatusBar::ShowStatusBar()
    {
        ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoScrollbar |
                                       ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_MenuBar;

        if (ImGui::BeginViewportSideBar("##Status bar",
                                        ImGui::GetMainViewport(),
                                        ImGuiDir_Down,
                                        ImGui::GetFrameHeight(),
                                        windowFlags))
        {
            if (ImGui::BeginMenuBar())
            {
                AddStatus();
                AddAnalysisType();

                ImGui::EndMenuBar();
            }
        }
        ImGui::End();
    }

    void StatusBar::AddStatus()
    {
        const auto& parameters = _setupState->SimulationConfig.Parameters;

        std::string status = std::format("{}  ·  {}  ·  {} × {} × {} grid",
                                         CreateProgressText(),
                                         _setupState->PartName,
                                         parameters.Columns,
                                         parameters.Rows,
                                         parameters.Layers);

        if (!_model->IsSimulationRunning())
        {
            status += std::format("  ·  Solved in {:.2f} s",
                                  _model->GetStatisticsData()->GetDurationInSeconds());
        }

        ImGui::TextUnformatted(status.c_str());
    }

    std::string StatusBar::CreateProgressText() const
    {
        if (!_model->IsSimulationRunning())
            return "Ready";

        if (_model->GetCurrentTimeStep() > 0)
            return std::format("Running time step {}", _model->GetCurrentTimeStep());

        return std::format("Running iteration {}", _model->GetCurrentIteration());
    }

    void StatusBar::AddAnalysisType()
    {
        const bool isTransient = _setupState->SimulationConfig.InitialConditions.has_value();
        const char* analysisType = isTransient ? "Transient" : "Steady-state";

        ImGui::SetCursorPosX(ImGui::GetWindowWidth() - ImGui::CalcTextSize(analysisType).x -
                             ImGui::GetStyle().ItemSpacing.x);
        ImGui::TextDisabled("%s", analysisType);
    }
}

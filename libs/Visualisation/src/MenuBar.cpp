#include "HeatTransfer/Visualisation/MenuBar.h"

namespace HeatTransfer::Visualisation
{
    MenuBar::MenuBar(std::shared_ptr<ConsoleLogger> logger,
                     std::shared_ptr<SetupState> setupState,
                     GLFWwindow* window)
        : IPanel(logger)
        , _setupState(setupState)
        , _window(window)
        , _isControlsPopupRequested(false)
        , _isAboutPopupRequested(false)
    {
    }

    void MenuBar::Render(std::shared_ptr<RendererModel> model)
    {
        _model = model;
        ShowMenuBar();
        AddControlsPopup();
        AddAboutPopup();
    }

    void MenuBar::ShowMenuBar()
    {
        if (ImGui::BeginMainMenuBar())
        {
            AddFileMenu();
            AddEditMenu();
            AddViewMenu();
            AddHelpMenu();

            ImGui::EndMainMenuBar();
        }
    }

    void MenuBar::AddFileMenu()
    {
        if (ImGui::BeginMenu("File"))
        {
            if (ImGui::MenuItem("Import part..."))
            {
                _setupState->ImportPartRequested = true;
            }

            if (ImGui::MenuItem(
                    "Export results...", nullptr, false, !_model->IsSimulationRunning()))
            {
                _setupState->ExportResultsRequested = true;
            }

            ImGui::Separator();

            if (ImGui::MenuItem("Exit"))
            {
                glfwSetWindowShouldClose(_window, GLFW_TRUE);
            }

            ImGui::EndMenu();
        }
    }

    void MenuBar::AddEditMenu()
    {
        if (ImGui::BeginMenu("Edit"))
        {
            if (ImGui::MenuItem("Simulation parameters..."))
            {
                _setupState->SimulationParametersRequested = true;
            }

            if (ImGui::MenuItem("Material properties..."))
            {
                _setupState->MaterialPropertiesRequested = true;
            }

            ImGui::Separator();

            const bool isRunning = _model->IsSimulationRunning();
            const bool isWellPosed = _setupState->SimulationConfig.BoundaryConditions.IsWellPosed();

            if (ImGui::MenuItem(
                    isRunning ? "Cancel run" : "Run", nullptr, false, isRunning || isWellPosed))
            {
                if (isRunning)
                    _model->CancelSimulation();
                else
                    StartSimulation();
            }

            ImGui::EndMenu();
        }
    }

    void MenuBar::StartSimulation()
    {
        auto config = std::make_shared<HeatTransfer::SimulationRunner::SimulationConfig>(
            _setupState->SimulationConfig);

        _model->UpdateModel(config);
    }

    void MenuBar::AddViewMenu()
    {
        if (ImGui::BeginMenu("View"))
        {
            if (ImGui::MenuItem("Reset view"))
            {
                _setupState->ResetViewsRequested = true;
            }

            ImGui::EndMenu();
        }
    }

    void MenuBar::AddHelpMenu()
    {
        if (ImGui::BeginMenu("Help"))
        {
            if (ImGui::MenuItem("Controls"))
            {
                _isControlsPopupRequested = true;
            }

            if (ImGui::MenuItem("About"))
            {
                _isAboutPopupRequested = true;
            }

            ImGui::EndMenu();
        }
    }

    void MenuBar::AddControlsPopup()
    {
        if (_isControlsPopupRequested)
        {
            ImGui::OpenPopup("Controls");
            _isControlsPopupRequested = false;
        }

        CentrePopupWindow();

        bool isOpen = true;

        if (ImGui::BeginPopupModal("Controls", &isOpen, ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::SeparatorText("3D views");
            AddControl("Rotate", "Right-drag");
            AddControl("Face a side of the box", "Double right-click it");
            AddControl("Zoom", "View scale slider");

            ImGui::SeparatorText("Part tab");
            AddControl("Select a surface", "Click");
            AddControl("Select several surfaces", "Ctrl+click");

            ImGui::SeparatorText("Convergence plot");
            AddControl("Pan", "Left-drag");
            AddControl("Zoom", "Scroll");
            AddControl("Zoom to a box", "Right-drag");
            AddControl("Fit the data", "Double-click");

            ImGui::EndPopup();
        }
    }

    void MenuBar::CentrePopupWindow()
    {
        ImGui::SetNextWindowPos(
            ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    }

    void MenuBar::AddControl(const char* action, const char* input)
    {
        const float inputOffset =
            ImGui::GetCursorPosX() + CONTROL_ACTION_WIDTH * ImGui::GetFontSize();

        ImGui::TextUnformatted(action);
        ImGui::SameLine(inputOffset);
        ImGui::TextUnformatted(input);
    }

    void MenuBar::AddAboutPopup()
    {
        if (_isAboutPopupRequested)
        {
            ImGui::OpenPopup("About");
            _isAboutPopupRequested = false;
        }

        CentrePopupWindow();

        bool isOpen = true;

        if (ImGui::BeginPopupModal("About", &isOpen, ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::TextUnformatted("Heat Transfer");
            ImGui::TextUnformatted("Steady-state and transient 3D heat conduction in STL parts");

            ImGui::Dummy(ImVec2(0.0f, 5.0f));

            ImGui::TextUnformatted("Built with Dear ImGui, ImPlot, ImPlot3D and libigl");
            ImGui::TextUnformatted(
                "Fonts: Noto Sans and Noto Sans Mono (SIL Open Font License 1.1)");

            ImGui::EndPopup();
        }
    }
}

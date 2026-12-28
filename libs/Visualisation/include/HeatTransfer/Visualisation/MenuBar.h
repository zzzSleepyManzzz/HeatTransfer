#pragma once

#include "HeatTransfer/Visualisation/IPanel.h"
#include "HeatTransfer/Visualisation/SetupState.h"

namespace HeatTransfer::Visualisation
{
    class MenuBar : public IPanel
    {
    public:
        MenuBar(std::shared_ptr<ConsoleLogger> logger,
                std::shared_ptr<SetupState> setupState,
                GLFWwindow* window);
        void Render(std::shared_ptr<RendererModel> model) override;

    private:
        static constexpr float CONTROL_ACTION_WIDTH = 9.0f;

        std::shared_ptr<SetupState> _setupState;
        GLFWwindow* _window;

        bool _isControlsPopupRequested;
        bool _isAboutPopupRequested;

        void ShowMenuBar();
        void AddFileMenu();
        void AddEditMenu();
        void StartSimulation();
        void AddViewMenu();
        void AddHelpMenu();
        void AddControlsPopup();
        static void CentrePopupWindow();
        static void AddControl(const char* action, const char* input);
        void AddAboutPopup();
    };
}

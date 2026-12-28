#pragma once

#include <string>

#include "HeatTransfer/Visualisation/IPanel.h"
#include "HeatTransfer/Visualisation/SetupState.h"

namespace HeatTransfer::Visualisation
{
    class StatusBar : public IPanel
    {
    public:
        StatusBar(std::shared_ptr<ConsoleLogger> logger, std::shared_ptr<SetupState> setupState);
        void Render(std::shared_ptr<RendererModel> model) override;

    private:
        std::shared_ptr<SetupState> _setupState;

        void ShowStatusBar();
        void AddStatus();
        std::string CreateProgressText() const;
        void AddFrameRateAndAnalysisType();
    };
}

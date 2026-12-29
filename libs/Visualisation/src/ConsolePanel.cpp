#include "HeatTransfer/Visualisation/ConsolePanel.h"

#include "HeatTransfer/Visualisation/Theme.h"

namespace HeatTransfer::Visualisation
{
    ConsolePanel::ConsolePanel(std::shared_ptr<ConsoleLogger> logger) : IPanel(logger) {}

    void ConsolePanel::Render(std::shared_ptr<RendererModel> model)
    {
        _model = model;
        ShowConsole();
    }

    void ConsolePanel::ShowConsole()
    {
        ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse;
        ImVec2 workAreaPosition = ImGui::GetMainViewport()->WorkPos;
        ImVec2 workAreaSize = ImGui::GetMainViewport()->WorkSize;

        ImGui::SetNextWindowSize(
            ImVec2(workAreaSize.x * 4.0f / 5.0f, workAreaSize.y * 1.0f / 4.0f));
        ImGui::SetNextWindowPos(ImVec2(workAreaPosition.x + workAreaSize.x / 5.0f,
                                       workAreaPosition.y + workAreaSize.y * 3.0f / 4.0f));

        ImGui::Begin("Messages", nullptr, windowFlags);
        {
            AddClearButton();
            ImGui::SameLine();
            AddCopyButton();
            AddLines();
        }
        ImGui::End();
    }

    void ConsolePanel::AddClearButton()
    {
        if (ImGui::Button("Clear"))
        {
            _logger->Clear();
        }
    }

    void ConsolePanel::AddCopyButton()
    {
        if (ImGui::Button("Copy"))
        {
            std::string allText = "";
            for (const auto& line : _logger->GetLines())
            {
                allText += line + "\n";
            }

            if (!allText.empty())
            {
                ImGui::SetClipboardText(allText.c_str());
            }
        }
    }

    void ConsolePanel::AddLines()
    {
        ImGui::BeginChild(
            "ConsoleScroll", ImVec2(0, 0), false, ImGuiWindowFlags_HorizontalScrollbar);

        Theme::PushMonospaceFont();

        for (const auto& line : _logger->GetLines())
        {
            ImGui::TextUnformatted(line.c_str());
        }

        Theme::PopMonospaceFont();

        ImGui::EndChild();
    }
}
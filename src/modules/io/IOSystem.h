#pragma once
#include "imgui.h"
#include "Theme.h"

class IOSystemModule {
public:
    void Render() {
        ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_BRIGHT);
        ImGui::SetWindowFontScale(1.5f);
        ImGui::TextUnformatted("I/O System");
        ImGui::SetWindowFontScale(1.f);
        ImGui::PopStyleColor();
        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_ChildBg, Theme::CARD);
        ImGui::BeginChild("##io_placeholder", {0,0}, false);
        ImGui::SetCursorPosX(20.f);
        ImGui::TextUnformatted("I/O Scheduling & Management");
        ImGui::SetCursorPosX(20.f);
        ImGui::TextUnformatted("(Placeholder – full implementation coming soon)");
        ImGui::EndChild();
        ImGui::PopStyleColor();
    }
};

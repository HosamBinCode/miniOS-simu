#include "App.h"
#include "Theme.h"
#include "imgui.h"

App::App() {}

void App::Render() {
    ImGuiIO& io = ImGui::GetIO();

    // Full-screen host window
    ImGui::SetNextWindowPos({0,0});
    ImGui::SetNextWindowSize(io.DisplaySize);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.f);
    ImGui::Begin("##host", nullptr,
        ImGuiWindowFlags_NoDecoration |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoBringToFrontOnFocus |
        ImGuiWindowFlags_NoNav);
    ImGui::PopStyleVar(2);

    RenderSidebar();
    ImGui::SameLine(0, 0);
    RenderMain();

    ImGui::End();
}

void App::RenderSidebar() {
    constexpr float W = 220.f;
    ImGui::PushStyleColor(ImGuiCol_ChildBg, Theme::SIDEBAR);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0.f, 0.f});
    ImGui::BeginChild("##sidebar", {W, 0.f}, false);
    ImGui::PopStyleVar();

    // Title
    ImGui::Dummy({0, 16.f});
    ImGui::SetCursorPosX(14.f);
    ImGui::PushStyleColor(ImGuiCol_Text, Theme::BLUE);
    ImGui::Text("Mini OS Simulator");
    ImGui::PopStyleColor();
    ImGui::SetCursorPosX(14.f);
    ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_DIM);
    ImGui::TextUnformatted("Interactive Learning Lab");
    ImGui::PopStyleColor();
    ImGui::Dummy({0, 12.f});
    ImGui::PushStyleColor(ImGuiCol_Separator, Theme::BORDER);
    ImGui::Separator();
    ImGui::PopStyleColor();
    ImGui::Dummy({0, 8.f});

    // Nav items
    static const char* ICONS[] = {
        "##", "##", "##", "##", "##", "##", "##", "##"
    };
    static const char* LABELS[] = {
        "Process & Thread",
        "CPU Scheduling",
        "Synchronization",
        "Deadlock Analyzer",
        "Memory Mgmt",
        "Virtual Memory",
        "File System",
        "I/O System",
    };
    static const char* EMOJIS[] = {
        "\xE2\x9A\x99",   // ⚙
        "\xF0\x9F\x93\x8A",// 📊
        "\xF0\x9F\x94\x92",// 🔒
        "\xF0\x9F\x92\x80",// 💀
        "\xF0\x9F\xA7\xA0",// 🧠
        "\xF0\x9F\x93\x84",// 📄
        "\xF0\x9F\x97\x82",// 🗂
        "\xF0\x9F\x96\xA5",// 🖥
    };
    (void)ICONS;

    for (int i = 0; i < 8; i++) {
        bool selected = (m_activeModule == i);

        if (selected) {
            ImGui::PushStyleColor(ImGuiCol_Button, Theme::BLUE);
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Theme::BLUE);
            ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_BRIGHT);
        } else {
            ImGui::PushStyleColor(ImGuiCol_Button, {0,0,0,0});
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, {1,1,1,0.05f});
            ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_DIM);
        }

        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.f);
        ImGui::SetCursorPosX(8.f);
        char lbl[64];
        snprintf(lbl, sizeof(lbl), " %s  %s##nav%d", EMOJIS[i], LABELS[i], i);
        if (ImGui::Button(lbl, {W - 16.f, 38.f}))
            m_activeModule = i;
        ImGui::PopStyleVar();
        ImGui::PopStyleColor(3);

        // badge (number)
        ImVec2 btnMax = ImGui::GetItemRectMax();
        ImVec2 btnMin = ImGui::GetItemRectMin();
        char badge[12]; snprintf(badge, sizeof(badge), "%d", i+1);
        ImVec2 ts = ImGui::CalcTextSize(badge);
        float bx = btnMax.x - ts.x - 14.f;
        float by = (btnMin.y + btnMax.y) * 0.5f - ts.y * 0.5f;
        ImGui::GetWindowDrawList()->AddText({bx, by},
            IM_COL32(100,110,140,200), badge);

        ImGui::Dummy({0, 2.f});
    }

    // Footer
    float wy = ImGui::GetWindowHeight();
    ImGui::SetCursorPosY(wy - 40.f);
    ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_DIM);
    ImGui::SetCursorPosX(14.f);
    ImGui::TextUnformatted("C++ & Dear ImGui");
    ImGui::PopStyleColor();

    ImGui::EndChild();
    ImGui::PopStyleColor(); // ChildBg
}

void App::RenderMain() {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, Theme::BG);
    ImGui::BeginChild("##main", {0, 0}, false);

    switch (m_activeModule) {
        case 0: m_procThread.Render();  break;
        case 1: m_cpuSched.Render();    break;
        case 2: m_sync.Render();        break;
        case 3: m_deadlock.Render();    break;
        case 4: m_memMgmt.Render();     break;
        case 5: m_virtMem.Render();     break;
        case 6: m_fileSystem.Render();  break;
        case 7: m_ioSystem.Render();    break;
    }

    ImGui::EndChild();
    ImGui::PopStyleColor();
}
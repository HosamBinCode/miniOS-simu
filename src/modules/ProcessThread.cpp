#include "ProcessThread.h"
#include "../Theme.h"
#include "imgui.h"
#include <cstdio>
#include <ctime>

ProcessThreadModule::ProcessThreadModule()
    : m_nextPid(0)
    , m_burstInput(10)
    , m_priorityInput(1)
    , m_arrivalInput(0)
    , m_memoryInput(256) {
    // Add some demo processes
    CreateProcess(10, 1, 0, 256);
    CreateProcess(5, 2, 1, 128);
    CreateProcess(8, 3, 2, 512);
    CreateProcess(3, 1, 0, 64);
}

void ProcessThreadModule::AddLog(const std::string& msg) {
    LogEntry entry;
    entry.text = msg;
    entry.timestamp = std::time(nullptr);
    m_log.push_back(entry);
    // Keep log size reasonable
    if (m_log.size() > 200) m_log.erase(m_log.begin());
}

void ProcessThreadModule::CreateProcess(int burst, int priority, int arrival, int memory) {
    ProcEntry p;
    p.id = m_nextPid++;
    p.name = "P" + std::to_string(p.id);
    p.state = ProcState::New;
    p.burst = burst;
    p.priority = priority;
    p.arrival = arrival;
    p.memory = memory;
    p.threads = 1; // default
    m_procs.push_back(p);
    char buf[256];
    snprintf(buf, sizeof(buf), "Process %s created (Burst=%d, Priority=%d, Arrival=%d, Memory=%dKB)",
             p.name.c_str(), burst, priority, arrival, memory);
    AddLog(buf);
}

void ProcessThreadModule::TerminateProcess(int index) {
    if (index < 0 || index >= (int)m_procs.size()) return;
    auto& p = m_procs[index];
    if (p.state == ProcState::Terminated) return;
    p.state = ProcState::Terminated;
    char buf[128];
    snprintf(buf, sizeof(buf), "Process %s terminated", p.name.c_str());
    AddLog(buf);
}

void ProcessThreadModule::ChangeState(int index, ProcState newState) {
    if (index < 0 || index >= (int)m_procs.size()) return;
    auto& p = m_procs[index];
    if (p.state == newState) return;
    if (p.state == ProcState::Terminated && newState != ProcState::Terminated) {
        AddLog("Cannot change state of terminated process");
        return;
    }
    const char* oldStr = "";
    switch (p.state) {
        case ProcState::New:        oldStr = "New"; break;
        case ProcState::Ready:      oldStr = "Ready"; break;
        case ProcState::Running:    oldStr = "Running"; break;
        case ProcState::Waiting:    oldStr = "Waiting"; break;
        case ProcState::Terminated: oldStr = "Terminated"; break;
    }
    const char* newStr = "";
    switch (newState) {
        case ProcState::New:        newStr = "New"; break;
        case ProcState::Ready:      newStr = "Ready"; break;
        case ProcState::Running:    newStr = "Running"; break;
        case ProcState::Waiting:    newStr = "Waiting"; break;
        case ProcState::Terminated: newStr = "Terminated"; break;
    }
    p.state = newState;
    char buf[128];
    snprintf(buf, sizeof(buf), "Process %s: %s → %s", p.name.c_str(), oldStr, newStr);
    AddLog(buf);
}

void ProcessThreadModule::RenderCreatePanel() {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, Theme::CARD);
    ImGui::BeginChild("##create_panel", {0, 100.f}, false);
    ImGui::Spacing();
    ImGui::SetCursorPosX(12.f);
    ImGui::TextUnformatted("Create New Process");
    ImGui::Spacing();

    ImGui::SetCursorPosX(12.f);
    ImGui::PushItemWidth(80);
    ImGui::Text("Burst"); ImGui::SameLine();
    ImGui::InputInt("##burst", &m_burstInput);
    m_burstInput = std::max(1, m_burstInput);
    ImGui::SameLine(0, 20);
    ImGui::Text("Priority"); ImGui::SameLine();
    ImGui::InputInt("##priority", &m_priorityInput);
    m_priorityInput = std::max(0, m_priorityInput);
    ImGui::SameLine(0, 20);
    ImGui::Text("Arrival"); ImGui::SameLine();
    ImGui::InputInt("##arrival", &m_arrivalInput);
    m_arrivalInput = std::max(0, m_arrivalInput);
    ImGui::SameLine(0, 20);
    ImGui::Text("Memory (KB)"); ImGui::SameLine();
    ImGui::InputInt("##memory", &m_memoryInput);
    m_memoryInput = std::max(0, m_memoryInput);
    ImGui::PopItemWidth();

    ImGui::SameLine(0, 20);
    ImGui::PushStyleColor(ImGuiCol_Button, Theme::BLUE);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Theme::BLUE_HOVER);
    if (ImGui::Button("Create Process", {120, 28})) {
        CreateProcess(m_burstInput, m_priorityInput, m_arrivalInput, m_memoryInput);
    }
    ImGui::PopStyleColor(2);
    ImGui::Spacing();
    ImGui::EndChild();
    ImGui::PopStyleColor();
    ImGui::Spacing();
}

void ProcessThreadModule::RenderProcessTable() {
    if (m_procs.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_DIM);
        ImGui::TextUnformatted("No processes. Create one above.");
        ImGui::PopStyleColor();
        return;
    }

    const char* cols[] = {"PID", "Name", "State", "Burst", "Priority", "Arrival", "Memory (KB)", "Threads", "Actions"};
    if (!ImGui::BeginTable("##proc_tbl", 9,
        ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY,
        {0, 300.f})) return;

    for (auto& c : cols) ImGui::TableSetupColumn(c);
    ImGui::TableHeadersRow();

    int toRemove = -1;
    for (int i = 0; i < (int)m_procs.size(); i++) {
        auto& p = m_procs[i];
        ImGui::TableNextRow();
        ImGui::TableNextColumn(); ImGui::Text("%d", p.id);
        ImGui::TableNextColumn(); ImGui::Text("%s", p.name.c_str());
        ImGui::TableNextColumn();
        ImVec4 stateColor = Theme::TEXT_DIM;
        switch (p.state) {
            case ProcState::New:        stateColor = Theme::CYAN; break;
            case ProcState::Ready:      stateColor = Theme::GREEN; break;
            case ProcState::Running:    stateColor = Theme::BLUE; break;
            case ProcState::Waiting:    stateColor = Theme::ORANGE; break;
            case ProcState::Terminated: stateColor = Theme::RED; break;
        }
        ImGui::PushStyleColor(ImGuiCol_Text, stateColor);
        const char* stateStr = (p.state == ProcState::New ? "New" :
                                p.state == ProcState::Ready ? "Ready" :
                                p.state == ProcState::Running ? "Running" :
                                p.state == ProcState::Waiting ? "Waiting" : "Terminated");
        ImGui::Text("%s", stateStr);
        ImGui::PopStyleColor();

        ImGui::TableNextColumn(); ImGui::Text("%d", p.burst);
        ImGui::TableNextColumn(); ImGui::Text("%d", p.priority);
        ImGui::TableNextColumn(); ImGui::Text("%d", p.arrival);
        ImGui::TableNextColumn(); ImGui::Text("%d", p.memory);
        ImGui::TableNextColumn(); ImGui::Text("%d", p.threads);

        ImGui::TableNextColumn();
        // State change combo
        ImGui::PushItemWidth(100);
        int currentState = (int)p.state;
        if (ImGui::Combo(("##state_combo"+std::to_string(i)).c_str(), &currentState,
                         "New\0Ready\0Running\0Waiting\0Terminated\0")) {
            ChangeState(i, (ProcState)currentState);
        }
        ImGui::PopItemWidth();
        ImGui::SameLine(0, 4);
        // Kill button
        ImGui::PushStyleColor(ImGuiCol_Button, Theme::RED);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Theme::ORANGE);
        if (ImGui::Button(("Kill##"+std::to_string(i)).c_str(), {40,0})) {
            TerminateProcess(i);
            toRemove = i;
        }
        ImGui::PopStyleColor(2);
    }
    ImGui::EndTable();
    if (toRemove >= 0 && toRemove < (int)m_procs.size()) {
        m_procs.erase(m_procs.begin() + toRemove);
    }
}

void ProcessThreadModule::RenderEventLog() {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, Theme::CARD2);
    ImGui::BeginChild("##event_log", {0, 200.f}, false, ImGuiWindowFlags_HorizontalScrollbar);
    ImGui::Spacing();
    ImGui::SetCursorPosX(12.f);
    ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_DIM);
    ImGui::TextUnformatted("Event Log");
    ImGui::PopStyleColor();
    ImGui::Separator();
    ImGui::Spacing();

    if (m_log.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_DIM);
        ImGui::SetCursorPosX(12.f);
        ImGui::TextUnformatted("No events yet.");
        ImGui::PopStyleColor();
    } else {
        for (auto& entry : m_log) {
            char timeBuf[20];
            struct tm* tm_info = localtime(&entry.timestamp);
            strftime(timeBuf, sizeof(timeBuf), "%H:%M:%S", tm_info);
            ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT);
            ImGui::SetCursorPosX(12.f);
            ImGui::Text("[%s] %s", timeBuf, entry.text.c_str());
            ImGui::PopStyleColor();
        }
        // Auto-scroll to bottom
        if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
            ImGui::SetScrollHereY(1.0f);
    }
    ImGui::EndChild();
    ImGui::PopStyleColor();
}

void ProcessThreadModule::Render() {
    ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_BRIGHT);
    ImGui::SetWindowFontScale(1.5f);
    ImGui::TextUnformatted("Process & Thread Simulator");
    ImGui::SetWindowFontScale(1.f);
    ImGui::PopStyleColor();
    ImGui::Spacing();

    RenderCreatePanel();
    RenderProcessTable();
    ImGui::Spacing();
    RenderEventLog();
}
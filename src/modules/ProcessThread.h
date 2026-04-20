#pragma once
#include "imgui.h"
#include <vector>
#include <string>
#include <ctime>

enum class ProcState { New, Ready, Running, Waiting, Terminated };

struct ProcEntry {
    int id;
    std::string name;
    ProcState state;
    int burst;
    int priority;
    int arrival;
    int memory;
    int threads;
};

struct LogEntry {
    std::string text;
    time_t timestamp;
};

class ProcessThreadModule {
public:
    ProcessThreadModule();
    void Render();

private:
    void RenderCreatePanel();
    void RenderProcessTable();
    void RenderEventLog();
    void AddLog(const std::string& msg);
    void CreateProcess(int burst, int priority, int arrival, int memory);
    void TerminateProcess(int index);
    void ChangeState(int index, ProcState newState);

    std::vector<ProcEntry> m_procs;
    std::vector<LogEntry>  m_log;
    int m_nextPid;

    // Input fields
    int m_burstInput;
    int m_priorityInput;
    int m_arrivalInput;
    int m_memoryInput;

    int m_activeTab; // not used anymore, we show everything in one view
};
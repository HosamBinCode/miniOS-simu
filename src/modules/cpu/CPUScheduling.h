#pragma once
#include "imgui.h"
#include <vector>
#include <string>

// ─────────────────────────────────────────────────────────────────────────────

struct Process {
    int pid;
    int burst;
    int priority;
    int arrival;
    // computed
    int start      = -1;
    int completion = 0;
    int wait       = 0;
    int tat        = 0;
    int response   = -1;
};

struct GanttSlot {
    int pid;
    int start;
    int end;
};

struct SchedResult {
    std::vector<GanttSlot> gantt;
    std::vector<Process>   procs;
    float avgWait     = 0;
    float avgTAT      = 0;
    float avgResponse = 0;
    float cpuUtil     = 0;
    float throughput  = 0;
};

// ─────────────────────────────────────────────────────────────────────────────

class CPUSchedulingModule {
public:
    CPUSchedulingModule();
    void Render();

private:
    void RunScheduler();
    SchedResult RunFCFS(std::vector<Process> procs);
    SchedResult RunSJF(std::vector<Process> procs);
    SchedResult RunRR(std::vector<Process> procs, int quantum);
    SchedResult RunPriority(std::vector<Process> procs);
    SchedResult RunMLFQ(std::vector<Process> procs);

    void RenderGantt(const SchedResult& r);
    void RenderTable(const SchedResult& r);
    void RenderStats(const SchedResult& r);
    void RenderCompare();

    // data
    std::vector<Process> m_procs;
    int m_burstInput    = 5;
    int m_priorityInput = 3;
    int m_arrivalInput  = 0;
    int m_rrQuantum     = 2;
    int m_activeTab     = 0;  // 0=FCFS 1=SJF 2=RR 3=Priority 4=MLFQ 5=Compare

    SchedResult m_result;
    bool m_dirty = true;
};
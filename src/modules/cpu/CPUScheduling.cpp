#include "CPUScheduling.h"
#include "../../Theme.h"
#include "imgui.h"
#include <algorithm>
#include <queue>
#include <numeric>
#include <cstring>

// ── helpers ───────────────────────────────────────────────────────────────────
static void computeStats(SchedResult& r) {
    if (r.procs.empty()) return;
    float sw=0,st=0,sr=0;
    int maxEnd=0;
    for (auto& p : r.procs) {
        sw += p.wait; st += p.tat; sr += p.response;
        if (p.completion > maxEnd) maxEnd = p.completion;
    }
    int n = (int)r.procs.size();
    r.avgWait     = sw / n;
    r.avgTAT      = st / n;
    r.avgResponse = sr / n;

    // CPU util: sum of bursts / total time
    int totalBurst = 0;
    for (auto& p : r.procs) totalBurst += p.burst;
    r.cpuUtil    = (maxEnd > 0) ? 100.f * totalBurst / maxEnd : 0;
    r.throughput = (maxEnd > 0) ? (float)n / maxEnd : 0;
}

// ── FCFS ──────────────────────────────────────────────────────────────────────
SchedResult CPUSchedulingModule::RunFCFS(std::vector<Process> procs) {
    std::sort(procs.begin(), procs.end(), [](auto& a, auto& b){
        return a.arrival < b.arrival || (a.arrival==b.arrival && a.pid<b.pid);
    });
    SchedResult r;
    int t = 0;
    for (auto& p : procs) {
        if (t < p.arrival) t = p.arrival;
        p.start    = t;
        p.response = t - p.arrival;
        t += p.burst;
        p.completion = t;
        p.tat  = p.completion - p.arrival;
        p.wait = p.tat - p.burst;
        r.gantt.push_back({p.pid, p.start, p.completion});
        r.procs.push_back(p);
    }
    computeStats(r);
    return r;
}

// ── SJF (non-preemptive) ──────────────────────────────────────────────────────
SchedResult CPUSchedulingModule::RunSJF(std::vector<Process> procs) {
    SchedResult r;
    int t = 0;
    std::vector<bool> done(procs.size(), false);
    int completed = 0, n = (int)procs.size();
    while (completed < n) {
        // pick shortest burst among arrived
        int best = -1;
        for (int i=0;i<n;i++) {
            if (!done[i] && procs[i].arrival<=t) {
                if (best<0 || procs[i].burst < procs[best].burst)
                    best = i;
            }
        }
        if (best < 0) { t++; continue; }
        auto& p = procs[best];
        p.start    = t;
        p.response = t - p.arrival;
        t += p.burst;
        p.completion = t;
        p.tat  = p.completion - p.arrival;
        p.wait = p.tat - p.burst;
        r.gantt.push_back({p.pid, p.start, p.completion});
        r.procs.push_back(p);
        done[best] = true;
        completed++;
    }
    computeStats(r);
    return r;
}

// ── Round Robin ───────────────────────────────────────────────────────────────
SchedResult CPUSchedulingModule::RunRR(std::vector<Process> procs, int quantum) {
    SchedResult r;
    int n = (int)procs.size();
    std::sort(procs.begin(), procs.end(), [](auto& a, auto& b){
        return a.arrival < b.arrival;
    });
    std::vector<int> remaining(n);
    for (int i=0;i<n;i++) remaining[i] = procs[i].burst;

    std::queue<int> rq;
    std::vector<bool> inQ(n, false);
    int t = 0;
    int enqueued = 0;
    // enqueue all that arrive at t=0
    for (int i=0;i<n;i++) {
        if (procs[i].arrival == 0) { rq.push(i); inQ[i]=true; enqueued++; }
    }

    while (!rq.empty()) {
        int i = rq.front(); rq.pop();
        auto& p = procs[i];
        if (p.start < 0) { p.start = t; p.response = t - p.arrival; }
        int run = std::min(quantum, remaining[i]);
        r.gantt.push_back({p.pid, t, t+run});
        t += run;
        remaining[i] -= run;
        // enqueue newly arrived
        for (int j=0;j<n;j++) {
            if (!inQ[j] && procs[j].arrival<=t) {
                rq.push(j); inQ[j]=true; enqueued++;
            }
        }
        if (remaining[i] > 0) {
            rq.push(i);
        } else {
            p.completion = t;
            p.tat  = p.completion - p.arrival;
            p.wait = p.tat - p.burst;
            r.procs.push_back(p);
        }
    }
    // sort result by pid
    std::sort(r.procs.begin(), r.procs.end(), [](auto& a, auto& b){ return a.pid<b.pid; });
    computeStats(r);
    return r;
}

// ── Priority (non-preemptive, lower number = higher priority) ─────────────────
SchedResult CPUSchedulingModule::RunPriority(std::vector<Process> procs) {
    SchedResult r;
    int n = (int)procs.size();
    std::vector<bool> done(n, false);
    int t = 0, completed = 0;
    while (completed < n) {
        int best = -1;
        for (int i=0;i<n;i++) {
            if (!done[i] && procs[i].arrival<=t) {
                if (best<0 || procs[i].priority < procs[best].priority)
                    best = i;
            }
        }
        if (best < 0) { t++; continue; }
        auto& p = procs[best];
        p.start    = t;
        p.response = t - p.arrival;
        t += p.burst;
        p.completion = t;
        p.tat  = p.completion - p.arrival;
        p.wait = p.tat - p.burst;
        r.gantt.push_back({p.pid, p.start, p.completion});
        r.procs.push_back(p);
        done[best] = true;
        completed++;
    }
    computeStats(r);
    return r;
}

// ── MLFQ (3 queues: q=2,4,8 RR then FCFS) ────────────────────────────────────
SchedResult CPUSchedulingModule::RunMLFQ(std::vector<Process> procs) {
    SchedResult r;
    int n = (int)procs.size();
    std::sort(procs.begin(), procs.end(), [](auto& a, auto& b){
        return a.arrival < b.arrival;
    });
    // 3 queues, quantums: 2, 4, 0(FCFS)
    static const int QUANTA[] = {2, 4, 0};
    std::vector<int> remaining(n), queueLevel(n, 0);
    for (int i=0;i<n;i++) remaining[i] = procs[i].burst;

    std::vector<std::queue<int>> qs(3);
    std::vector<bool> inQ(n, false);
    int t = 0, done = 0;

    auto enqueueArrived = [&](){
        for (int i=0;i<n;i++)
            if (!inQ[i] && remaining[i]>0 && procs[i].arrival<=t)
            { qs[queueLevel[i]].push(i); inQ[i]=true; }
    };
    enqueueArrived();

    while (done < n) {
        bool ran = false;
        for (int q=0;q<3;q++) {
            if (qs[q].empty()) continue;
            int i = qs[q].front(); qs[q].pop();
            inQ[i] = false;
            auto& p = procs[i];
            if (p.start < 0) { p.start = t; p.response = t - p.arrival; }
            int quantum = (q<2) ? QUANTA[q] : remaining[i];
            int run = std::min(quantum, remaining[i]);
            r.gantt.push_back({p.pid, t, t+run});
            t += run;
            remaining[i] -= run;
            enqueueArrived();
            if (remaining[i] > 0) {
                // demote
                if (queueLevel[i] < 2) queueLevel[i]++;
                qs[queueLevel[i]].push(i);
                inQ[i] = true;
            } else {
                p.completion = t;
                p.tat  = p.completion - p.arrival;
                p.wait = p.tat - p.burst;
                r.procs.push_back(p);
                done++;
            }
            ran = true;
            break;
        }
        if (!ran) { t++; enqueueArrived(); }
    }
    std::sort(r.procs.begin(), r.procs.end(), [](auto& a, auto& b){ return a.pid<b.pid; });
    computeStats(r);
    return r;
}

// ── Constructor / sample data ─────────────────────────────────────────────────
CPUSchedulingModule::CPUSchedulingModule() {
    m_procs = {
        {0,2,2,0},{1,1,1,0},{2,8,4,0},{3,4,2,0},{4,5,3,0}
    };
    RunScheduler();
}

void CPUSchedulingModule::RunScheduler() {
    switch (m_activeTab) {
        case 0: m_result = RunFCFS(m_procs);              break;
        case 1: m_result = RunSJF(m_procs);               break;
        case 2: m_result = RunRR(m_procs, m_rrQuantum);   break;
        case 3: m_result = RunPriority(m_procs);          break;
        case 4: m_result = RunMLFQ(m_procs);              break;
        default: break;
    }
    m_dirty = false;
}

// ── Gantt Chart ───────────────────────────────────────────────────────────────
void CPUSchedulingModule::RenderGantt(const SchedResult& r) {
    if (r.gantt.empty()) return;
    ImGui::Text("Gantt Chart");
    ImGui::Spacing();

    ImDrawList* dl = ImGui::GetWindowDrawList();
    float barH   = 36.f;
    float labelH = 20.f;
    float tickH  = 16.f;
    float startX = ImGui::GetCursorScreenPos().x;
    float startY = ImGui::GetCursorScreenPos().y;

    int maxT = 0;
    for (auto& s : r.gantt) maxT = std::max(maxT, s.end);

    float avail = ImGui::GetContentRegionAvail().x - 10.f;
    float scale = avail / std::max(maxT, 1);

    // Draw slots
    float y = startY;
    for (auto& s : r.gantt) {
        float x0 = startX + s.start * scale;
        float x1 = startX + s.end   * scale;
        ImVec4 col4 = Theme::procColor(s.pid);
        ImU32  col  = IM_COL32((int)(col4.x*255),(int)(col4.y*255),(int)(col4.z*255),255);
        dl->AddRectFilled({x0, y}, {x1, y+barH}, col, 4.f);
        dl->AddRect({x0, y}, {x1, y+barH}, IM_COL32(0,0,0,80), 4.f);
        char buf[8]; snprintf(buf,sizeof(buf),"P%d",s.pid+1);
        ImVec2 ts = ImGui::CalcTextSize(buf);
        float tw = x1-x0;
        if (ts.x < tw-4) {
            dl->AddText({x0+(tw-ts.x)*0.5f, y+(barH-ts.y)*0.5f},
                        IM_COL32(255,255,255,220), buf);
        }
    }

    // Tick marks
    float tickY = startY + barH + 4.f;
    // draw every unit or every few
    int step = std::max(1, maxT/20);
    for (int t=0; t<=maxT; t+=step) {
        float tx = startX + t * scale;
        dl->AddLine({tx, startY}, {tx, startY+barH}, IM_COL32(255,255,255,30));
        dl->AddLine({tx, tickY}, {tx, tickY+6.f}, IM_COL32(180,180,180,200));
        char buf[8]; snprintf(buf,sizeof(buf),"%d",t);
        dl->AddText({tx-ImGui::CalcTextSize(buf).x*0.5f, tickY+7.f},
                    IM_COL32(150,160,180,255), buf);
    }

    ImGui::Dummy({avail, barH + labelH + tickH + 8.f});
}

// ── Per-process table ─────────────────────────────────────────────────────────
void CPUSchedulingModule::RenderTable(const SchedResult& r) {
    if (r.procs.empty()) return;
    static const char* cols[] = {"PID","Burst","Arrival","Start","Completion","Wait","TAT","Response"};
    if (!ImGui::BeginTable("##sched_tbl", 8,
        ImGuiTableFlags_Borders|ImGuiTableFlags_RowBg|ImGuiTableFlags_SizingFixedFit)) return;
    for (auto& c : cols) ImGui::TableSetupColumn(c);
    ImGui::TableHeadersRow();
    for (auto& p : r.procs) {
        ImGui::TableNextRow();
        ImGui::TableNextColumn(); ImGui::Text("P%d", p.pid+1);
        ImGui::TableNextColumn(); ImGui::Text("%d", p.burst);
        ImGui::TableNextColumn(); ImGui::Text("%d", p.arrival);
        ImGui::TableNextColumn();
            if (p.start>=0) ImGui::Text("%d",p.start); else ImGui::TextUnformatted("—");
        ImGui::TableNextColumn(); ImGui::Text("%d", p.completion);
        ImGui::TableNextColumn(); ImGui::Text("%d", p.wait);
        ImGui::TableNextColumn(); ImGui::Text("%d", p.tat);
        ImGui::TableNextColumn(); ImGui::Text("%d", p.response);
    }
    ImGui::EndTable();
}

// ── Stats cards ───────────────────────────────────────────────────────────────
void CPUSchedulingModule::RenderStats(const SchedResult& r) {
    struct Card { const char* label; char val[32]; };
    Card cards[5];
    snprintf(cards[0].val,32,"%.2f",r.avgWait);     cards[0].label="Avg Wait";
    snprintf(cards[1].val,32,"%.2f",r.avgTAT);      cards[1].label="Avg TAT";
    snprintf(cards[2].val,32,"%.2f",r.avgResponse);  cards[2].label="Avg Response";
    snprintf(cards[3].val,32,"%.1f%%",r.cpuUtil);    cards[3].label="CPU Util";
    snprintf(cards[4].val,32,"%.3f",r.throughput);   cards[4].label="Throughput";

    float cardW = (ImGui::GetContentRegionAvail().x - 40.f) / 5.f;
    for (int i=0;i<5;i++) {
        ImGui::PushStyleColor(ImGuiCol_ChildBg, Theme::CARD2);
        ImGui::BeginChild(("##sc"+std::to_string(i)).c_str(), {cardW, 72.f}, false);
        ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_DIM);
        ImGui::TextUnformatted(cards[i].label);
        ImGui::PopStyleColor();
        ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_BRIGHT);
        ImGui::SetWindowFontScale(1.35f);
        ImGui::TextUnformatted(cards[i].val);
        ImGui::SetWindowFontScale(1.f);
        ImGui::PopStyleColor();
        ImGui::EndChild();
        ImGui::PopStyleColor();
        if (i<4) ImGui::SameLine(0,8);
    }
}

// ── Compare tab ───────────────────────────────────────────────────────────────
void CPUSchedulingModule::RenderCompare() {
    static const char* NAMES[] = {"FCFS","SJF","RR","Priority","MLFQ"};
    SchedResult results[5] = {
        RunFCFS(m_procs),
        RunSJF(m_procs),
        RunRR(m_procs, m_rrQuantum),
        RunPriority(m_procs),
        RunMLFQ(m_procs)
    };

    ImGui::Spacing();
    if (!ImGui::BeginTable("##cmp", 6,
        ImGuiTableFlags_Borders|ImGuiTableFlags_RowBg|ImGuiTableFlags_SizingFixedFit)) return;
    ImGui::TableSetupColumn("Algorithm", ImGuiTableColumnFlags_WidthFixed, 110.f);
    ImGui::TableSetupColumn("Avg Wait");
    ImGui::TableSetupColumn("Avg TAT");
    ImGui::TableSetupColumn("Avg Response");
    ImGui::TableSetupColumn("CPU Util %");
    ImGui::TableSetupColumn("Throughput");
    ImGui::TableHeadersRow();

    for (int i=0;i<5;i++) {
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImVec4 col4 = Theme::procColor(i);
        ImGui::PushStyleColor(ImGuiCol_Text, col4);
        ImGui::TextUnformatted(NAMES[i]);
        ImGui::PopStyleColor();
        ImGui::TableNextColumn(); ImGui::Text("%.2f", results[i].avgWait);
        ImGui::TableNextColumn(); ImGui::Text("%.2f", results[i].avgTAT);
        ImGui::TableNextColumn(); ImGui::Text("%.2f", results[i].avgResponse);
        ImGui::TableNextColumn(); ImGui::Text("%.1f%%", results[i].cpuUtil);
        ImGui::TableNextColumn(); ImGui::Text("%.3f", results[i].throughput);
    }
    ImGui::EndTable();
}

// ── Main Render ───────────────────────────────────────────────────────────────
void CPUSchedulingModule::Render() {
    ImGui::SetWindowFontScale(1.0f);
    ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_BRIGHT);
    ImGui::SetWindowFontScale(1.5f);
    ImGui::TextUnformatted("CPU Scheduling Laboratory");
    ImGui::SetWindowFontScale(1.0f);
    ImGui::PopStyleColor();
    ImGui::Spacing();

    // ── Input row ───────────────────────────────────────────────────────────
    ImGui::PushItemWidth(80);
    ImGui::Text("Burst"); ImGui::SameLine();
    if (ImGui::InputInt("##b", &m_burstInput)) m_burstInput=std::max(1,m_burstInput);
    ImGui::SameLine(0,12);
    ImGui::Text("Priority"); ImGui::SameLine();
    if (ImGui::InputInt("##p", &m_priorityInput)) m_priorityInput=std::max(1,m_priorityInput);
    ImGui::SameLine(0,12);
    ImGui::Text("Arrival"); ImGui::SameLine();
    if (ImGui::InputInt("##a", &m_arrivalInput)) m_arrivalInput=std::max(0,m_arrivalInput);
    ImGui::SameLine(0,12);
    ImGui::Text("RR Quantum"); ImGui::SameLine();
    if (ImGui::InputInt("##q", &m_rrQuantum)) {
        m_rrQuantum = std::max(1,m_rrQuantum); m_dirty=true;
    }
    ImGui::PopItemWidth();
    ImGui::SameLine(0,12);

    ImGui::PushStyleColor(ImGuiCol_Button, Theme::BLUE);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Theme::BLUE_HOVER);
    if (ImGui::Button("Add", {60,0})) {
        int pid = (int)m_procs.size();
        m_procs.push_back({pid, m_burstInput, m_priorityInput, m_arrivalInput});
        m_dirty = true;
    }
    ImGui::PopStyleColor(2);
    ImGui::SameLine(0,8);
    ImGui::PushStyleColor(ImGuiCol_Button, Theme::ORANGE);
    if (ImGui::Button("Load Sample", {100,0})) {
        m_procs = {{0,2,2,0},{1,1,1,0},{2,8,4,0},{3,4,2,0},{4,5,3,0}};
        m_dirty = true;
    }
    ImGui::PopStyleColor();
    ImGui::SameLine(0,8);
    ImGui::PushStyleColor(ImGuiCol_Button, Theme::RED);
    if (ImGui::Button("Clear", {60,0})) {
        m_procs.clear(); m_dirty=true;
    }
    ImGui::PopStyleColor();

    ImGui::Spacing();

    // ── Process table ───────────────────────────────────────────────────────
    if (ImGui::BeginTable("##procs", 5,
        ImGuiTableFlags_Borders|ImGuiTableFlags_RowBg|ImGuiTableFlags_SizingFixedFit)) {
        ImGui::TableSetupColumn("PID",      ImGuiTableColumnFlags_WidthFixed, 60.f);
        ImGui::TableSetupColumn("Burst",    ImGuiTableColumnFlags_WidthFixed, 80.f);
        ImGui::TableSetupColumn("Priority", ImGuiTableColumnFlags_WidthFixed, 80.f);
        ImGui::TableSetupColumn("Arrival",  ImGuiTableColumnFlags_WidthFixed, 80.f);
        ImGui::TableSetupColumn("",         ImGuiTableColumnFlags_WidthFixed, 80.f);
        ImGui::TableHeadersRow();
        int toRemove = -1;
        for (int i=0;i<(int)m_procs.size();i++) {
            auto& p = m_procs[i];
            ImGui::TableNextRow();
            ImGui::TableNextColumn(); ImGui::Text("P%d",p.pid+1);
            ImGui::TableNextColumn(); ImGui::Text("%d",p.burst);
            ImGui::TableNextColumn(); ImGui::Text("%d",p.priority);
            ImGui::TableNextColumn(); ImGui::Text("%d",p.arrival);
            ImGui::TableNextColumn();
            ImGui::PushStyleColor(ImGuiCol_Text, Theme::RED);
            if (ImGui::SmallButton(("Remove##r"+std::to_string(i)).c_str()))
                toRemove = i;
            ImGui::PopStyleColor();
        }
        if (toRemove>=0) { m_procs.erase(m_procs.begin()+toRemove); m_dirty=true; }
        ImGui::EndTable();
    }

    ImGui::Spacing();

    // ── Algorithm tabs ──────────────────────────────────────────────────────
    static const char* TAB_NAMES[] = {"FCFS","SJF","Round Robin","Priority","MLFQ","Compare All"};
    if (ImGui::BeginTabBar("##sched_tabs")) {
        for (int i=0;i<6;i++) {
            if (ImGui::BeginTabItem(TAB_NAMES[i])) {
                if (m_activeTab != i) { m_activeTab=i; m_dirty=true; }
                ImGui::EndTabItem();
            }
        }
        ImGui::EndTabBar();
    }

    if (m_dirty && m_activeTab < 5) RunScheduler();

    ImGui::Spacing();

    if (m_activeTab == 5) {
        RenderCompare();
        return;
    }

    // Stats
    if (!m_result.procs.empty()) {
        RenderStats(m_result);
        ImGui::Spacing();

        ImGui::PushStyleColor(ImGuiCol_ChildBg, Theme::CARD);
        ImGui::BeginChild("##gantt_child", {0, 100.f}, false);
        RenderGantt(m_result);
        ImGui::EndChild();
        ImGui::PopStyleColor();

        ImGui::Spacing();
        RenderTable(m_result);
    }
}
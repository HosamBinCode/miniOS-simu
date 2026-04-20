#include <climits>

#include "MemoryMgmt.h"
#include "../../Theme.h"
#include "imgui.h"
#include <numeric>
#include <algorithm>

// ── Helpers ───────────────────────────────────────────────────────────────────
static const ImVec4 PID_COLORS[] = {
    Theme::RED, Theme::GREEN, Theme::BLUE,
    Theme::PURPLE, Theme::ORANGE, Theme::CYAN,
    Theme::PINK, Theme::YELLOW
};
static ImVec4 pidColor(int pid) {
    if (pid < 0) return {0.25f,0.28f,0.35f,1.f};
    return PID_COLORS[pid % 8];
}

MemoryMgmtModule::MemoryMgmtModule() {
    // Pre-built fragmented state matching screenshots
    m_mem = {
        {0,   100, 0},   // P1
        {100,  50, -1},  // free 50
        {150, 200, 1},   // P2
        {350, 150, -1},  // free 150
        {500,  80, 2},   // P3
        {580, 300, -1},  // free 300
        {880,  60, 3},   // P4
        {940,  84, -1},  // free 84
    };
    m_nextPid = 4;
}

// ── Allocation algorithms ─────────────────────────────────────────────────────
AllocResult MemoryMgmtModule::FirstFit(const std::vector<MemBlock>& mem, int size, int pid) {
    AllocResult r; r.blocks = mem;
    for (int i=0;i<(int)r.blocks.size();i++) {
        if (r.blocks[i].isFree() && r.blocks[i].size >= size) {
            r.holeUsed = i;
            r.leftover = r.blocks[i].size - size;
            r.blocks[i].pid  = pid;
            r.blocks[i].size = size;
            if (r.leftover > 0) {
                MemBlock rem{r.blocks[i].address+size, r.leftover, -1};
                r.blocks.insert(r.blocks.begin()+i+1, rem);
            }
            return r;
        }
    }
    return r; // no fit
}

AllocResult MemoryMgmtModule::BestFit(const std::vector<MemBlock>& mem, int size, int pid) {
    AllocResult r; r.blocks = mem;
    int best=-1, bestSz=INT_MAX;
    for (int i=0;i<(int)r.blocks.size();i++)
        if (r.blocks[i].isFree() && r.blocks[i].size>=size && r.blocks[i].size<bestSz)
            { best=i; bestSz=r.blocks[i].size; }
    if (best<0) return r;
    r.holeUsed = best;
    r.leftover = r.blocks[best].size - size;
    r.blocks[best].pid  = pid;
    r.blocks[best].size = size;
    if (r.leftover > 0) {
        MemBlock rem{r.blocks[best].address+size, r.leftover, -1};
        r.blocks.insert(r.blocks.begin()+best+1, rem);
    }
    return r;
}

AllocResult MemoryMgmtModule::WorstFit(const std::vector<MemBlock>& mem, int size, int pid) {
    AllocResult r; r.blocks = mem;
    int worst=-1, worstSz=-1;
    for (int i=0;i<(int)r.blocks.size();i++)
        if (r.blocks[i].isFree() && r.blocks[i].size>=size && r.blocks[i].size>worstSz)
            { worst=i; worstSz=r.blocks[i].size; }
    if (worst<0) return r;
    r.holeUsed = worst;
    r.leftover = r.blocks[worst].size - size;
    r.blocks[worst].pid  = pid;
    r.blocks[worst].size = size;
    if (r.leftover > 0) {
        MemBlock rem{r.blocks[worst].address+size, r.leftover, -1};
        r.blocks.insert(r.blocks.begin()+worst+1, rem);
    }
    return r;
}

void MemoryMgmtModule::Compact() {
    // gather processes in order
    std::vector<MemBlock> newMem;
    int addr = 0;
    for (auto& b : m_mem)
        if (!b.isFree()) { newMem.push_back({addr, b.size, b.pid}); addr+=b.size; }
    // total size
    int total=0;
    for (auto& b : m_mem) total+=b.size;
    if (addr < total) newMem.push_back({addr, total-addr, -1});
    m_mem = newMem;
}

// ── Memory bar visual ─────────────────────────────────────────────────────────
void MemoryMgmtModule::RenderMemoryBar(const std::vector<MemBlock>& mem, float barH) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    float avail = ImGui::GetContentRegionAvail().x - 10.f;
    float startX = ImGui::GetCursorScreenPos().x;
    float startY = ImGui::GetCursorScreenPos().y;

    int total = 0;
    for (auto& b : mem) total += b.size;
    if (total == 0) return;

    float x = startX;
    for (auto& b : mem) {
        float w = avail * (float)b.size / total;
        ImVec4 col4 = pidColor(b.pid);
        ImU32  col  = IM_COL32((int)(col4.x*255),(int)(col4.y*255),(int)(col4.z*255),220);
        dl->AddRectFilled({x, startY}, {x+w, startY+barH}, col, 2.f);
        dl->AddRect({x, startY}, {x+w, startY+barH}, IM_COL32(0,0,0,60));
        // label inside if enough space
        char lbl[16];
        if (b.isFree()) snprintf(lbl,sizeof(lbl),"%d",b.size);
        else            snprintf(lbl,sizeof(lbl),"P%d",b.pid+1);
        ImVec2 ts = ImGui::CalcTextSize(lbl);
        if (ts.x < w-4)
            dl->AddText({x+(w-ts.x)*0.5f, startY+(barH-ts.y)*0.5f},
                        IM_COL32(255,255,255,200), lbl);
        x += w;
    }
    ImGui::Dummy({avail, barH + 4.f});
}

// ── Stats ─────────────────────────────────────────────────────────────────────
void MemoryMgmtModule::RenderStats() {
    int totalFree = 0, freeHoles = 0, extFrag = 0, maxFree = 0;
    for (auto& b : m_mem) {
        if (b.isFree()) {
            totalFree += b.size;
            freeHoles++;
            if (b.size > maxFree) maxFree = b.size;
        }
    }
    extFrag = totalFree - maxFree; // could be allocated if compacted

    float cardW = (ImGui::GetContentRegionAvail().x - 30.f) / 4.f;
    struct Card { const char* label; char val[32]; };
    Card cards[4];
    snprintf(cards[0].val,32,"%d",totalFree); cards[0].label="Total Free";
    snprintf(cards[1].val,32,"%d",extFrag);   cards[1].label="Ext. Fragmentation";
    snprintf(cards[2].val,32,"%d",freeHoles); cards[2].label="Free Holes";
    int total=0; for (auto& b:m_mem) total+=b.size;
    int blocks=(int)m_mem.size();
    snprintf(cards[3].val,32,"%d",blocks);    cards[3].label="Total Blocks";

    for (int i=0;i<4;i++) {
        ImGui::PushStyleColor(ImGuiCol_ChildBg, Theme::CARD2);
        ImGui::BeginChild(("##msc"+std::to_string(i)).c_str(), {cardW, 72.f}, false);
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
        if (i<3) ImGui::SameLine(0,8);
    }
}

// ── Compare all ───────────────────────────────────────────────────────────────
void MemoryMgmtModule::RenderCompare() {
    struct AlgoInfo { const char* name; AllocResult res; ImVec4 col; };
    // Identify fitting holes
    std::vector<int> fittingIdx;
    for (int i=0;i<(int)m_mem.size();i++)
        if (m_mem[i].isFree() && m_mem[i].size >= m_allocSize) fittingIdx.push_back(i);

    ImGui::Spacing();
    ImGui::PushStyleColor(ImGuiCol_ChildBg, Theme::CARD2);
    ImGui::BeginChild("##holes", {0,60.f}, false);
    ImGui::Text("Free holes that fit %d:", m_allocSize);
    ImGui::SameLine();
    for (int idx : fittingIdx) {
        auto& b = m_mem[idx];
        char lbl[48]; snprintf(lbl,sizeof(lbl),"Hole #%d: %d @ %d", idx, b.size, b.address);
        ImGui::PushStyleColor(ImGuiCol_Button, Theme::CARD);
        ImGui::SmallButton(lbl);
        ImGui::PopStyleColor();
        ImGui::SameLine(0,6);
    }
    ImGui::EndChild();
    ImGui::PopStyleColor();
    ImGui::Spacing();

    static const char* ALGO_NAMES[] = {"First Fit","Best Fit","Worst Fit"};
    static const char* ALGO_DESC[]  = {
        "picks the FIRST hole that fits (scans from address 0)",
        "picks the SMALLEST hole that fits (minimizes leftover)",
        "picks the LARGEST hole that fits (maximizes leftover)"
    };
    static const ImVec4 ALGO_COLS[] = { Theme::BLUE, Theme::GREEN, Theme::RED };

    AllocResult results[3] = {
        FirstFit(m_mem, m_allocSize, m_nextPid),
        BestFit (m_mem, m_allocSize, m_nextPid),
        WorstFit(m_mem, m_allocSize, m_nextPid),
    };

    for (int i=0;i<3;i++) {
        ImGui::PushStyleColor(ImGuiCol_ChildBg, Theme::CARD);
        ImGui::BeginChild(("##algo"+std::to_string(i)).c_str(), {0, 110.f}, false);
        ImGui::Spacing();
        ImGui::SetCursorPosX(12.f);
        ImGui::PushStyleColor(ImGuiCol_Text, ALGO_COLS[i]);
        ImGui::Text("  %s", ALGO_NAMES[i]);
        ImGui::PopStyleColor();
        ImGui::SameLine(0,6);
        ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_DIM);
        ImGui::Text("— %s", ALGO_DESC[i]);
        ImGui::PopStyleColor();

        if (results[i].holeUsed >= 0) {
            auto& h = m_mem[results[i].holeUsed];
            ImGui::SetCursorPosX(12.f);
            ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_DIM);
            ImGui::Text("  \xe2\x86\x92 chooses hole #%d (%d @ %d), leftover: %d",
                results[i].holeUsed, h.size, h.address, results[i].leftover);
            ImGui::PopStyleColor();
        } else {
            ImGui::PushStyleColor(ImGuiCol_Text, Theme::RED);
            ImGui::TextUnformatted("  No suitable hole found");
            ImGui::PopStyleColor();
        }
        ImGui::SetCursorPosX(10.f);
        ImGui::Dummy({0,4.f});
        RenderMemoryBar(results[i].blocks, 30.f);
        ImGui::EndChild();
        ImGui::PopStyleColor();
        ImGui::Spacing();
    }
}

// ── Main render ───────────────────────────────────────────────────────────────
void MemoryMgmtModule::Render() {
    ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_BRIGHT);
    ImGui::SetWindowFontScale(1.5f);
    ImGui::TextUnformatted("Memory Management");
    ImGui::SetWindowFontScale(1.f);
    ImGui::PopStyleColor();
    ImGui::Spacing();

    // Controls
    static const char* ALGOS[] = {"First Fit","Best Fit","Worst Fit"};
    ImGui::PushItemWidth(100);
    ImGui::Text("Size"); ImGui::SameLine();
    ImGui::InputInt("##ms", &m_allocSize);
    m_allocSize = std::max(1, m_allocSize);
    ImGui::PopItemWidth();
    ImGui::SameLine(0,12);
    ImGui::PushItemWidth(110);
    ImGui::Combo("Algorithm", &m_allocAlgo, ALGOS, 3);
    ImGui::PopItemWidth();
    ImGui::SameLine(0,12);

    ImGui::PushStyleColor(ImGuiCol_Button, Theme::BLUE);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Theme::BLUE_HOVER);
    if (ImGui::Button(("Allocate P"+std::to_string(m_nextPid+1)).c_str(), {100,0})) {
        AllocResult r;
        switch (m_allocAlgo) {
            case 0: r = FirstFit(m_mem, m_allocSize, m_nextPid); break;
            case 1: r = BestFit (m_mem, m_allocSize, m_nextPid); break;
            case 2: r = WorstFit(m_mem, m_allocSize, m_nextPid); break;
        }
        if (r.holeUsed >= 0) { m_mem = r.blocks; m_nextPid++; }
    }
    ImGui::PopStyleColor(2);
    ImGui::SameLine(0,8);
    if (ImGui::Button("Compact")) Compact();
    ImGui::SameLine(0,8);
    ImGui::PushStyleColor(ImGuiCol_Button, Theme::ORANGE);
    if (ImGui::Button("Load Fragmented Demo")) {
        m_mem = {
            {0,100,0},{100,50,-1},{150,200,1},
            {350,150,-1},{500,80,2},{580,300,-1},
            {880,60,3},{940,84,-1}
        };
        m_nextPid=4;
    }
    ImGui::PopStyleColor();
    ImGui::SameLine(0,8);
    ImGui::PushStyleColor(ImGuiCol_Button, Theme::BLUE);
    if (ImGui::Button("Compare All")) m_showCompare = !m_showCompare;
    ImGui::PopStyleColor();
    ImGui::SameLine(0,8);
    ImGui::PushStyleColor(ImGuiCol_Button, Theme::RED);
    if (ImGui::Button("Reset")) {
        m_mem = {
            {0,100,0},{100,50,-1},{150,200,1},
            {350,150,-1},{500,80,2},{580,300,-1},
            {880,60,3},{940,84,-1}
        };
        m_nextPid=4;
    }
    ImGui::PopStyleColor();

    ImGui::Spacing();
    ImGui::Text("Memory Map");
    ImGui::Spacing();
    RenderMemoryBar(m_mem, 36.f);

    // Legend
    std::vector<int> pids;
    for (auto& b : m_mem) if (!b.isFree()) {
        if (std::find(pids.begin(),pids.end(),b.pid)==pids.end()) pids.push_back(b.pid);
    }
    ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_DIM);
    for (int p : pids) {
        ImVec4 c = pidColor(p);
        ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            {ImGui::GetCursorScreenPos().x+10,ImGui::GetCursorScreenPos().y+10},
            IM_COL32((int)(c.x*255),(int)(c.y*255),(int)(c.z*255),220), 2.f);
        ImGui::Dummy({12,10}); ImGui::SameLine(0,4);
        int sz=0; for(auto& b:m_mem) if(b.pid==p) sz+=b.size;
        ImGui::Text("P%d (%d)", p+1, sz); ImGui::SameLine(0,12);
    }
    // free dot
    ImVec4 fc = pidColor(-1);
    ImGui::GetWindowDrawList()->AddRectFilled(
        ImGui::GetCursorScreenPos(),
        {ImGui::GetCursorScreenPos().x+10,ImGui::GetCursorScreenPos().y+10},
        IM_COL32((int)(fc.x*255),(int)(fc.y*255),(int)(fc.z*255),220), 2.f);
    ImGui::Dummy({12,10}); ImGui::SameLine(0,4);
    ImGui::TextUnformatted("Free");
    ImGui::PopStyleColor();
    ImGui::Spacing();

    RenderStats();
    ImGui::Spacing();

    if (m_showCompare) {
        ImGui::PushStyleColor(ImGuiCol_ChildBg, Theme::CARD);
        ImGui::BeginChild("##cmpbox", {0,0}, false);
        ImGui::Text("Algorithm Comparison — allocating size %d", m_allocSize);
        ImGui::Spacing();
        RenderCompare();
        ImGui::EndChild();
        ImGui::PopStyleColor();
    }
}
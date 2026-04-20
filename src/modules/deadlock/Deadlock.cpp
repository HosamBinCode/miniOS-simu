#include "Deadlock.h"
#include "../../Theme.h"
#include "imgui.h"
#include <cstring>
#include <cstdio>

// ─────────────────────────────────────────────────────────────────────────────
DeadlockModule::DeadlockModule() {
    // Demo data matching screenshot
    m_state.numProcs = 5;
    m_state.numRes   = 3;
    // Allocation
    int alloc[5][3] = {{0,1,0},{2,0,0},{3,0,2},{2,1,1},{0,0,2}};
    int maxR [5][3] = {{7,5,3},{3,2,2},{9,0,2},{2,2,2},{4,3,3}};
    for (int i=0;i<5;i++) for (int j=0;j<3;j++) {
        m_state.alloc [i][j] = alloc[i][j];
        m_state.maxReq[i][j] = maxR [i][j];
    }
    m_state.available[0]=3; m_state.available[1]=3; m_state.available[2]=2;
    ComputeNeed();
    m_result = RunBankers(m_state);
    m_dirty = false;
}

void DeadlockModule::ComputeNeed() {
    for (int i=0;i<m_state.numProcs;i++)
        for (int j=0;j<m_state.numRes;j++)
            m_state.need[i][j] = m_state.maxReq[i][j] - m_state.alloc[i][j];
}

// ── Banker's Algorithm ────────────────────────────────────────────────────────
BankersResult DeadlockModule::RunBankers(const BankersState& s) {
    BankersResult r;
    int work[MAX_RES];
    memcpy(work, s.available, sizeof(int)*s.numRes);
    bool finish[MAX_PROCS] = {};
    int  safeSeq[MAX_PROCS]; int seqLen=0;

    while (seqLen < s.numProcs) {
        BankersResult::Round round;
        memcpy(round.work, work, sizeof(int)*s.numRes);
        bool found = false;

        for (int i=0;i<s.numProcs;i++) {
            if (finish[i]) continue;
            BankersResult::Round::ProcCheck pc;
            pc.pid = i;
            // check need[i] <= work
            bool ok=true;
            for (int j=0;j<s.numRes;j++) {
                pc.need[j] = s.need[i][j];
                pc.work[j] = work[j];
                if (s.need[i][j] > work[j]) { ok=false; }
            }
            pc.canRun = ok;
            round.checks.push_back(pc);

            if (ok && !found) {
                found = true;
                round.chosen = i;
                // P_i runs → releases alloc
                for (int j=0;j<s.numRes;j++) {
                    round.newWork[j] = work[j] + s.alloc[i][j];
                }
                memcpy(work, round.newWork, sizeof(int)*s.numRes);
                finish[i] = true;
                safeSeq[seqLen++] = i;
            }
        }
        r.rounds.push_back(round);
        if (!found) break;
    }

    r.safe = (seqLen == s.numProcs);
    if (r.safe)
        r.sequence = std::vector<int>(safeSeq, safeSeq+seqLen);
    return r;
}

// ── RAG Tab (simplified text view) ───────────────────────────────────────────
void DeadlockModule::RenderRAGTab() {
    ImGui::Spacing();
    ImGui::PushStyleColor(ImGuiCol_ChildBg, Theme::CARD);
    ImGui::BeginChild("##rag", {0,0}, false);
    ImGui::Spacing();
    ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_DIM);
    ImGui::TextWrapped("Resource Allocation Graph (RAG) visualizes which processes hold "
                       "which resources and which are waiting. A cycle in the RAG indicates "
                       "a potential deadlock.\n\n"
                       "Nodes: Circles = Processes, Squares = Resources\n"
                       "Edges: P\xe2\x86\x92R = request, R\xe2\x86\x92P = assignment\n\n"
                       "Current state from Banker's data:");
    ImGui::PopStyleColor();
    ImGui::Spacing();

    // Simple text-based RAG representation
    for (int i=0;i<m_state.numProcs;i++) {
        ImGui::PushStyleColor(ImGuiCol_Text, Theme::BLUE);
        ImGui::Text("  P%d", i);
        ImGui::PopStyleColor();
        ImGui::SameLine(60);
        ImGui::TextUnformatted("holds:");
        ImGui::SameLine();
        bool any=false;
        for (int j=0;j<m_state.numRes;j++) {
            if (m_state.alloc[i][j]>0) {
                if(any) ImGui::SameLine(0,4);
                ImGui::Text("R%d(%d)", j, m_state.alloc[i][j]);
                any=true;
            }
        }
        if (!any) { ImGui::SameLine(); ImGui::PushStyleColor(ImGuiCol_Text,Theme::TEXT_DIM); ImGui::TextUnformatted("nothing"); ImGui::PopStyleColor(); }
        ImGui::SameLine(260);
        ImGui::TextUnformatted("needs:");
        ImGui::SameLine();
        any=false;
        for (int j=0;j<m_state.numRes;j++) {
            if (m_state.need[i][j]>0) {
                if(any) ImGui::SameLine(0,4);
                ImGui::PushStyleColor(ImGuiCol_Text, Theme::ORANGE);
                ImGui::Text("R%d(%d)",j,m_state.need[i][j]);
                ImGui::PopStyleColor();
                any=true;
            }
        }
        if (!any) { ImGui::SameLine(); ImGui::PushStyleColor(ImGuiCol_Text,Theme::GREEN); ImGui::TextUnformatted("nothing (done)"); ImGui::PopStyleColor(); }
    }
    ImGui::Spacing();
    if (m_result.safe) {
        ImGui::PushStyleColor(ImGuiCol_Text, Theme::GREEN);
        ImGui::TextUnformatted("  \xe2\x9c\x93 No cycle detected — system is SAFE");
    } else {
        ImGui::PushStyleColor(ImGuiCol_Text, Theme::RED);
        ImGui::TextUnformatted("  \xe2\x9c\x97 Potential deadlock — system is UNSAFE");
    }
    ImGui::PopStyleColor();
    ImGui::EndChild();
    ImGui::PopStyleColor();
}

// ── Banker's Tab ─────────────────────────────────────────────────────────────
void DeadlockModule::RenderBankersTab() {
    // Controls
    ImGui::PushStyleColor(ImGuiCol_Button, Theme::CARD2);
    if (ImGui::Button("Load Demo")) {
        *this = DeadlockModule();
    }
    ImGui::PopStyleColor();
    ImGui::SameLine(0,8);
    ImGui::PushStyleColor(ImGuiCol_Button, Theme::BLUE);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Theme::BLUE_HOVER);
    if (ImGui::Button("+ Process") && m_state.numProcs<MAX_PROCS) {
        memset(m_state.alloc [m_state.numProcs],0,sizeof(int)*MAX_RES);
        memset(m_state.maxReq[m_state.numProcs],0,sizeof(int)*MAX_RES);
        m_state.numProcs++;
        m_dirty=true;
    }
    ImGui::PopStyleColor(2);
    ImGui::Spacing();

    // Safe/Unsafe banner
    if (!m_dirty) {
        ImVec4 bannerCol = m_result.safe ? Theme::GREEN : Theme::RED;
        ImGui::PushStyleColor(ImGuiCol_ChildBg, {bannerCol.x*.15f,bannerCol.y*.15f,bannerCol.z*.15f,1.f});
        ImGui::BeginChild("##banner", {0,40.f}, false);
        ImGui::SetCursorPosX(14.f); ImGui::SetCursorPosY(10.f);
        ImGui::PushStyleColor(ImGuiCol_Text, bannerCol);
        if (m_result.safe) {
            std::string seq = "Safe! Sequence: ";
            for (int i=0;i<(int)m_result.sequence.size();i++) {
                if(i) seq += " \xe2\x86\x92 ";
                seq += "P"+std::to_string(m_result.sequence[i]);
            }
            ImGui::TextUnformatted(seq.c_str());
        } else {
            ImGui::TextUnformatted("UNSAFE — Deadlock possible!");
        }
        ImGui::PopStyleColor();
        ImGui::EndChild();
        ImGui::PopStyleColor();
        ImGui::Spacing();
    }

    // Matrices side-by-side
    float halfW = (ImGui::GetContentRegionAvail().x - 20.f) * 0.5f;

    auto renderMatrix = [&](const char* title, int data[MAX_PROCS][MAX_RES], bool editable){
        ImGui::BeginChild((std::string("##mx")+title).c_str(), {halfW, 0.f}, false, ImGuiWindowFlags_NoScrollbar);
        ImGui::Text("%s", title);
        ImGui::Spacing();
        if (ImGui::BeginTable((std::string("##t")+title).c_str(),
            m_state.numRes+1, ImGuiTableFlags_Borders|ImGuiTableFlags_SizingFixedFit)) {
            ImGui::TableSetupColumn("Proc", ImGuiTableColumnFlags_WidthFixed, 50.f);
            for (int j=0;j<m_state.numRes;j++) {
                char h[4]; snprintf(h,sizeof(h),"R%d",j);
                ImGui::TableSetupColumn(h, ImGuiTableColumnFlags_WidthFixed, 60.f);
            }
            ImGui::TableHeadersRow();
            for (int i=0;i<m_state.numProcs;i++) {
                ImGui::TableNextRow();
                ImGui::TableNextColumn(); ImGui::Text("P%d",i);
                for (int j=0;j<m_state.numRes;j++) {
                    ImGui::TableNextColumn();
                    if (editable) {
                        char id[16]; snprintf(id,sizeof(id),"##%s%d%d",title,i,j);
                        ImGui::PushItemWidth(50);
                        if (ImGui::InputInt(id,&data[i][j],0,0)) {
                            if(data[i][j]<0)data[i][j]=0;
                            ComputeNeed(); m_dirty=true;
                        }
                        ImGui::PopItemWidth();
                    } else ImGui::Text("%d",data[i][j]);
                }
            }
            ImGui::EndTable();
        }
        ImGui::EndChild();
    };

    float matH = 30.f + m_state.numProcs * 28.f + 50.f;
    ImGui::PushStyleColor(ImGuiCol_ChildBg, {0,0,0,0});
    ImGui::BeginChild("##mxrow", {0, matH}, false, ImGuiWindowFlags_NoScrollbar);
    renderMatrix("Allocation Matrix", m_state.alloc,  true);
    ImGui::SameLine(0,16);
    renderMatrix("Max Matrix",        m_state.maxReq, true);
    ImGui::EndChild();
    ImGui::PopStyleColor();

    // Available
    ImGui::Spacing();
    ImGui::TextUnformatted("Available");
    ImGui::SameLine(0,12);
    for (int j=0;j<m_state.numRes;j++) {
        char lbl[4]; snprintf(lbl,sizeof(lbl),"R%d",j);
        ImGui::Text("%s",lbl); ImGui::SameLine(0,4);
        ImGui::PushItemWidth(60);
        char id[12]; snprintf(id,sizeof(id),"##av%d",j);
        if (ImGui::InputInt(id,&m_state.available[j],0,0)) {
            if(m_state.available[j]<0)m_state.available[j]=0;
            m_dirty=true;
        }
        ImGui::PopItemWidth();
        ImGui::SameLine(0,12);
    }
    ImGui::Spacing();

    // Need matrix (read-only)
    ImGui::TextUnformatted("Need Matrix (Max \xe2\x80\x93 Allocation)");
    ImGui::Spacing();
    if (ImGui::BeginTable("##need", m_state.numRes+1,
        ImGuiTableFlags_Borders|ImGuiTableFlags_RowBg|ImGuiTableFlags_SizingFixedFit)) {
        ImGui::TableSetupColumn("Proc", ImGuiTableColumnFlags_WidthFixed, 50.f);
        for (int j=0;j<m_state.numRes;j++) {
            char h[4]; snprintf(h,sizeof(h),"R%d",j);
            ImGui::TableSetupColumn(h, ImGuiTableColumnFlags_WidthFixed, 50.f);
        }
        ImGui::TableHeadersRow();
        for (int i=0;i<m_state.numProcs;i++) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn(); ImGui::Text("P%d",i);
            for (int j=0;j<m_state.numRes;j++) {
                ImGui::TableNextColumn(); ImGui::Text("%d",m_state.need[i][j]);
            }
        }
        ImGui::EndTable();
    }

    // Run if dirty
    if (m_dirty) { m_result = RunBankers(m_state); m_dirty=false; }

    ImGui::Spacing();

    // Algorithm walkthrough
    ImGui::PushStyleColor(ImGuiCol_ChildBg, Theme::CARD);
    ImGui::BeginChild("##walkthrough", {0,0}, false);
    ImGui::Spacing();
    ImGui::SetCursorPosX(12.f);
    ImGui::Text("Algorithm Walkthrough");
    ImGui::Spacing();
    ImGui::SetCursorPosX(12.f);
    ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_BRIGHT);
    ImGui::TextUnformatted("How Banker's Algorithm works:");
    ImGui::PopStyleColor();
    ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_DIM);
    ImGui::SetCursorPosX(14.f);
    ImGui::TextUnformatted("1. Compute Need = Max - Allocation for each process.");
    ImGui::SetCursorPosX(14.f);
    ImGui::TextUnformatted("2. Initialize Work = Available (the resources the system can hand out right now).");
    ImGui::SetCursorPosX(14.f);
    ImGui::TextWrapped("3. Find any unfinished process Pi where Need[i] \xe2\x89\xa4 Work (every resource type).\n"
                       "   \xe2\x80\x94 If found: pretend Pi runs to completion and releases its resources "
                       "\xe2\x86\x92 Work = Work + Allocation[i]. Add Pi to the safe sequence.\n"
                       "   \xe2\x80\x94 If not found: no process can finish \xe2\x86\x92 UNSAFE (deadlock possible).\n"
                       "4. Repeat until all processes are in the sequence (SAFE) or stuck.");
    ImGui::PopStyleColor();
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // Round-by-round
    for (int ri=0;ri<(int)m_result.rounds.size();ri++) {
        auto& round = m_result.rounds[ri];
        ImGui::PushStyleColor(ImGuiCol_ChildBg, Theme::CARD2);
        ImGui::BeginChild(("##rnd"+std::to_string(ri)).c_str(), {0, 0.f}, false);
        ImGui::Spacing();
        ImGui::SetCursorPosX(12.f);
        ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_BRIGHT);
        ImGui::Text("Round %d", ri+1);
        ImGui::PopStyleColor();
        ImGui::SetCursorPosX(14.f);

        // Work line
        std::string workStr = "Work = [";
        for (int j=0;j<m_state.numRes;j++) {
            if(j) workStr+=", ";
            workStr+=std::to_string(round.work[j]);
        }
        workStr+="]";
        ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_DIM);
        ImGui::TextUnformatted(workStr.c_str());
        ImGui::PopStyleColor();

        // Each process check
        for (auto& pc : round.checks) {
            ImGui::SetCursorPosX(14.f);
            bool chosen = (pc.pid == round.chosen);
            if (pc.canRun) {
                ImGui::PushStyleColor(ImGuiCol_Text, Theme::GREEN);
                ImGui::Text("  \xe2\x9c\x93 P%d:", pc.pid);
            } else {
                ImGui::PushStyleColor(ImGuiCol_Text, Theme::RED);
                ImGui::Text("  \xc3\x97 P%d:", pc.pid);
            }
            ImGui::PopStyleColor();
            ImGui::SameLine(0,6);

            // Need vs Work comparison
            std::string cmp = "Need=[";
            for(int j=0;j<m_state.numRes;j++){if(j)cmp+=", ";cmp+=std::to_string(pc.need[j]);}
            cmp+="] \xe2\x89\xa4 Work=[";
            for(int j=0;j<m_state.numRes;j++){if(j)cmp+=", ";cmp+=std::to_string(pc.work[j]);}
            cmp+="]";
            ImGui::PushStyleColor(ImGuiCol_Text, pc.canRun?Theme::TEXT:Theme::RED);
            ImGui::TextUnformatted(cmp.c_str());
            ImGui::PopStyleColor();
            if (pc.canRun && chosen) {
                ImGui::SetCursorPosX(14.f);
                ImGui::PushStyleColor(ImGuiCol_Text, Theme::GREEN);
                ImGui::Text("  \xe2\x86\x92 can run");
                ImGui::PopStyleColor();
                ImGui::SetCursorPosX(14.f);
                ImGui::PushStyleColor(ImGuiCol_Text,Theme::TEXT_DIM);
                std::string rel = "  P"+std::to_string(pc.pid)+" finishes \xe2\x86\x92 releases Allocation["+std::to_string(pc.pid)+"]=";
                rel+="["; for(int j=0;j<m_state.numRes;j++){if(j)rel+=", ";rel+=std::to_string(m_state.alloc[pc.pid][j]);} rel+="]";
                ImGui::TextUnformatted(rel.c_str());
                ImGui::PopStyleColor();
                // New work line
                ImGui::SetCursorPosX(14.f);
                ImGui::PushStyleColor(ImGuiCol_Text,Theme::TEXT_DIM);
                std::string nw="  Work = [";
                for(int j=0;j<m_state.numRes;j++){if(j)nw+=", ";nw+=std::to_string(round.work[j]);}
                nw+="] + [";
                for(int j=0;j<m_state.numRes;j++){if(j)nw+=", ";nw+=std::to_string(m_state.alloc[pc.pid][j]);}
                nw+="] = [";
                for(int j=0;j<m_state.numRes;j++){if(j)nw+=", ";nw+=std::to_string(round.newWork[j]);}
                nw+="]";
                ImGui::TextUnformatted(nw.c_str());
                ImGui::PopStyleColor();
            }
        }
        ImGui::Spacing();
        ImGui::EndChild();
        ImGui::PopStyleColor();
        ImGui::Spacing();
    }

    // Final line
    if (m_result.safe) {
        ImGui::PushStyleColor(ImGuiCol_Text, Theme::GREEN);
        std::string fin = "All processes finished. Safe sequence: ";
        for (int i=0;i<(int)m_result.sequence.size();i++) {
            if(i) fin+=" \xe2\x86\x92 ";
            fin+="P"+std::to_string(m_result.sequence[i]);
        }
        ImGui::TextUnformatted(fin.c_str());
        ImGui::PopStyleColor();
    } else {
        ImGui::PushStyleColor(ImGuiCol_Text, Theme::RED);
        ImGui::TextUnformatted("System is UNSAFE — deadlock possible!");
        ImGui::PopStyleColor();
    }
    ImGui::Spacing();
    ImGui::EndChild();
    ImGui::PopStyleColor();
}

// ── Main render ───────────────────────────────────────────────────────────────
void DeadlockModule::Render() {
    ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_BRIGHT);
    ImGui::SetWindowFontScale(1.5f);
    ImGui::TextUnformatted("Deadlock Analyzer");
    ImGui::SetWindowFontScale(1.f);
    ImGui::PopStyleColor();
    ImGui::Spacing();

    if (ImGui::BeginTabBar("##dl_tabs")) {
        if (ImGui::BeginTabItem("Resource Allocation Graph")) {
            if (m_activeTab!=0) m_activeTab=0;
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Banker's Algorithm")) {
            if (m_activeTab!=1) m_activeTab=1;
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    ImGui::Spacing();
    if (m_activeTab==0) RenderRAGTab();
    else                RenderBankersTab();
}
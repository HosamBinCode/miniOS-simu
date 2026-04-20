#include "modules/vm/VirtualMemory.h"
#include "../../Theme.h"
#include "../../Theme.h"
#include "imgui.h"
#include <sstream>
#include <algorithm>
#include <queue>
#include <climits>
#include <cstring>

// ─────────────────────────────────────────────────────────────────────────────
static std::vector<int> parseRefs(const char* s) {
    std::vector<int> v;
    std::stringstream ss(s);
    std::string tok;
    while (std::getline(ss, tok, ',')) {
        try { v.push_back(std::stoi(tok)); } catch(...) {}
    }
    return v;
}

// ── FIFO ──────────────────────────────────────────────────────────────────────
VMResult VirtualMemoryModule::RunFIFO(const std::vector<int>& refs, int nf) {
    VMResult r;
    std::vector<int> frames(nf, -1);
    std::queue<int> fifo;  // stores positions (index into frames)
    int ptr = 0; // next victim index

    for (int ref : refs) {
        VMStep s; s.ref = ref;
        // check hit
        bool hit = false;
        for (int x : frames) if (x==ref) { hit=true; break; }
        s.fault  = !hit;
        s.victim = -1;

        if (!hit) {
            r.pageFaults++;
            int vIdx = ptr % nf;
            s.victim = frames[vIdx];
            frames[vIdx] = ref;
            ptr++;
        } else r.hits++;

        s.frames = frames;
        // build FIFO queue string
        std::string q = "[";
        // show current frames in FIFO order from oldest to newest
        for (int i=0;i<nf;i++) {
            int idx = (ptr + i) % nf;
            if (frames[idx]<0) continue;
            if (q.size()>1) q += " \xe2\x86\x92 ";
            q += std::to_string(frames[idx]);
        }
        q += "]";
        s.extra = q;
        r.steps.push_back(s);
    }
    r.faultRate = refs.empty()?0:100.f*r.pageFaults/refs.size();
    return r;
}

// ── LRU ──────────────────────────────────────────────────────────────────────
VMResult VirtualMemoryModule::RunLRU(const std::vector<int>& refs, int nf) {
    VMResult r;
    std::vector<int> frames(nf, -1);
    std::vector<int> lruTime(nf, -1); // last use time

    for (int t=0;t<(int)refs.size();t++) {
        int ref = refs[t];
        VMStep s; s.ref = ref;

        bool hit = false;
        for (int i=0;i<nf;i++) {
            if (frames[i]==ref) {
                hit = true;
                lruTime[i] = t;
                break;
            }
        }
        s.fault = !hit; s.victim=-1;

        if (!hit) {
            r.pageFaults++;
            // find LRU frame (smallest lruTime)
            int evict=0;
            for (int i=1;i<nf;i++) if (lruTime[i]<lruTime[evict]) evict=i;
            s.victim = frames[evict];
            frames[evict] = ref;
            lruTime[evict] = t;
        } else r.hits++;

        s.frames = frames;
        // LRU stack string: bottom = least recently used
        // sort frames by lruTime ascending
        std::vector<std::pair<int,int>> sorted;
        for (int i=0;i<nf;i++) if(frames[i]>=0) sorted.push_back({lruTime[i],frames[i]});
        std::sort(sorted.begin(),sorted.end());
        std::string st = "[";
        for (int i=0;i<(int)sorted.size();i++) {
            if (i) st += " \xe2\x86\x92 ";
            st += std::to_string(sorted[i].second);
        }
        st += "]";
        s.extra = st;
        r.steps.push_back(s);
    }
    r.faultRate = refs.empty()?0:100.f*r.pageFaults/refs.size();
    return r;
}

// ── Optimal ───────────────────────────────────────────────────────────────────
VMResult VirtualMemoryModule::RunOptimal(const std::vector<int>& refs, int nf) {
    VMResult r;
    std::vector<int> frames(nf, -1);

    for (int t=0;t<(int)refs.size();t++) {
        int ref = refs[t];
        VMStep s; s.ref=ref;
        bool hit=false;
        for (int x:frames) if(x==ref){hit=true;break;}
        s.fault=!hit; s.victim=-1;

        if (!hit) {
            r.pageFaults++;
            // find frame to replace: furthest next use
            int evict=-1, evictNext=-1;
            for (int i=0;i<nf;i++) {
                if (frames[i]<0) { evict=i; break; }
                int nextUse=INT_MAX;
                for (int j=t+1;j<(int)refs.size();j++)
                    if (refs[j]==frames[i]) { nextUse=j; break; }
                if (nextUse > evictNext) { evictNext=nextUse; evict=i; }
            }
            s.victim = frames[evict];
            frames[evict]=ref;
        } else r.hits++;

        s.frames=frames;
        s.extra="";
        r.steps.push_back(s);
    }
    r.faultRate = refs.empty()?0:100.f*r.pageFaults/refs.size();
    return r;
}

// ── Clock ──────────────────────────────────────────────────────────────────────
VMResult VirtualMemoryModule::RunClock(const std::vector<int>& refs, int nf) {
    VMResult r;
    std::vector<int> frames(nf, -1);
    std::vector<int> refBit(nf, 0);
    int hand=0;

    for (int ref:refs) {
        VMStep s; s.ref=ref;
        bool hit=false;
        for (int i=0;i<nf;i++) {
            if (frames[i]==ref) { hit=true; refBit[i]=1; break; }
        }
        s.fault=!hit; s.victim=-1;

        if (!hit) {
            r.pageFaults++;
            // clock sweep
            while (true) {
                if (refBit[hand]==0) {
                    s.victim=frames[hand];
                    frames[hand]=ref;
                    refBit[hand]=1;
                    hand=(hand+1)%nf;
                    break;
                }
                refBit[hand]=0;
                hand=(hand+1)%nf;
            }
        } else r.hits++;

        s.frames=frames;
        // clock state
        std::string cl="[";
        for(int i=0;i<nf;i++){
            if(i) cl+=", ";
            cl+=(frames[i]<0?"_":std::to_string(frames[i]));
            cl+=(refBit[i]?"*":"");
        }
        cl+="] hand="+std::to_string(hand);
        s.extra=cl;
        r.steps.push_back(s);
    }
    r.faultRate=refs.empty()?0:100.f*r.pageFaults/refs.size();
    return r;
}

// ─────────────────────────────────────────────────────────────────────────────
void VirtualMemoryModule::Recompute() {
    m_refs = parseRefs(m_refStr);
    switch(m_activeTab) {
        case 0: m_result = RunFIFO   (m_refs,m_frames); break;
        case 1: m_result = RunLRU    (m_refs,m_frames); break;
        case 2: m_result = RunOptimal(m_refs,m_frames); break;
        case 3: m_result = RunClock  (m_refs,m_frames); break;
        default: break;
    }
    m_dirty=false;
}

VirtualMemoryModule::VirtualMemoryModule() {
    strncpy(m_refStr,"1,2,3,4,2,1,5,6,2,1,2,3,7,6,3,2,1,2,3,6",sizeof(m_refStr)-1);
    Recompute();
}

// ── Step table ────────────────────────────────────────────────────────────────
void VirtualMemoryModule::RenderTable(const VMResult& r, const char* extraHeader) {
    int nf = m_frames;
    // columns: Step | Ref | F0..Fn | Fault? | Victim | extra
    int ncols = 5 + nf;
    if (!ImGui::BeginTable("##vm_tbl", ncols,
        ImGuiTableFlags_Borders|ImGuiTableFlags_RowBg|
        ImGuiTableFlags_ScrollY|ImGuiTableFlags_SizingFixedFit,
        {0, 400.f})) return;

    ImGui::TableSetupScrollFreeze(0,1);
    ImGui::TableSetupColumn("Step",   ImGuiTableColumnFlags_WidthFixed, 50.f);
    ImGui::TableSetupColumn("Ref",    ImGuiTableColumnFlags_WidthFixed, 50.f);
    for (int i=0;i<nf;i++) {
        char fn[8]; snprintf(fn,sizeof(fn),"F%d",i);
        ImGui::TableSetupColumn(fn, ImGuiTableColumnFlags_WidthFixed, 45.f);
    }
    ImGui::TableSetupColumn("Fault?", ImGuiTableColumnFlags_WidthFixed, 60.f);
    ImGui::TableSetupColumn("Victim", ImGuiTableColumnFlags_WidthFixed, 60.f);
    ImGui::TableSetupColumn(extraHeader, ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();

    for (int i=0;i<(int)r.steps.size();i++) {
        auto& s = r.steps[i];
        ImGui::TableNextRow();
        ImGui::TableNextColumn(); ImGui::Text("%d",i+1);
        ImGui::TableNextColumn();
        ImGui::PushStyleColor(ImGuiCol_Text, s.fault?Theme::BLUE:Theme::TEXT);
        ImGui::Text("%d",s.ref);
        ImGui::PopStyleColor();
        for (int f=0;f<nf;f++) {
            ImGui::TableNextColumn();
            if (f<(int)s.frames.size() && s.frames[f]>=0) {
                bool isNew = s.fault && s.frames[f]==s.ref;
                ImGui::PushStyleColor(ImGuiCol_Text, isNew?Theme::BLUE:Theme::TEXT);
                ImGui::Text("%d",s.frames[f]);
                ImGui::PopStyleColor();
            } else ImGui::TextUnformatted("–");
        }
        ImGui::TableNextColumn();
        if (s.fault) {
            ImGui::PushStyleColor(ImGuiCol_Text, Theme::RED);
            ImGui::TextUnformatted("\xc3\x97");
        } else {
            ImGui::PushStyleColor(ImGuiCol_Text, Theme::GREEN);
            ImGui::TextUnformatted("\xe2\x9c\x93");
        }
        ImGui::PopStyleColor();
        ImGui::TableNextColumn();
        if (s.victim>=0) {
            ImGui::PushStyleColor(ImGuiCol_Text, Theme::ORANGE);
            ImGui::Text("%d",s.victim);
            ImGui::PopStyleColor();
        } else {
            ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_DIM);
            ImGui::TextUnformatted("–");
            ImGui::PopStyleColor();
        }
        ImGui::TableNextColumn();
        ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_DIM);
        ImGui::TextUnformatted(s.extra.c_str());
        ImGui::PopStyleColor();
    }
    ImGui::EndTable();
}

// ── Compare ───────────────────────────────────────────────────────────────────
void VirtualMemoryModule::RenderCompare() {
    static const char* NAMES[] = {"FIFO","LRU","Optimal","Clock"};
    VMResult results[4] = {
        RunFIFO   (m_refs,m_frames),
        RunLRU    (m_refs,m_frames),
        RunOptimal(m_refs,m_frames),
        RunClock  (m_refs,m_frames),
    };
    if (!ImGui::BeginTable("##vm_cmp", 4,
        ImGuiTableFlags_Borders|ImGuiTableFlags_RowBg|ImGuiTableFlags_SizingFixedFit)) return;
    ImGui::TableSetupColumn("Algorithm", ImGuiTableColumnFlags_WidthFixed, 110.f);
    ImGui::TableSetupColumn("Page Faults");
    ImGui::TableSetupColumn("Hits");
    ImGui::TableSetupColumn("Fault Rate %");
    ImGui::TableHeadersRow();
    for (int i=0;i<4;i++) {
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::PushStyleColor(ImGuiCol_Text, Theme::procColor(i));
        ImGui::TextUnformatted(NAMES[i]);
        ImGui::PopStyleColor();
        ImGui::TableNextColumn(); ImGui::Text("%d",results[i].pageFaults);
        ImGui::TableNextColumn(); ImGui::Text("%d",results[i].hits);
        ImGui::TableNextColumn(); ImGui::Text("%.1f%%",results[i].faultRate);
    }
    ImGui::EndTable();
}

// ── Main render ───────────────────────────────────────────────────────────────
void VirtualMemoryModule::Render() {
    ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_BRIGHT);
    ImGui::SetWindowFontScale(1.5f);
    ImGui::TextUnformatted("Virtual Memory Simulator");
    ImGui::SetWindowFontScale(1.f);
    ImGui::PopStyleColor();
    ImGui::Spacing();

    // Reference string input
    ImGui::Text("Reference String (comma-separated)");
    ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x - 120.f);
    if (ImGui::InputText("##refs", m_refStr, sizeof(m_refStr))) m_dirty=true;
    ImGui::PopItemWidth();
    ImGui::SameLine(0,8);
    ImGui::Text("Frames"); ImGui::SameLine();
    ImGui::PushItemWidth(60);
    if (ImGui::InputInt("##nf",&m_frames)) {
        m_frames=std::max(1,std::min(m_frames,10)); m_dirty=true;
    }
    ImGui::PopItemWidth();
    ImGui::SameLine(0,8);
    ImGui::PushStyleColor(ImGuiCol_Button, Theme::CARD2);
    if (ImGui::Button("Sample")) {
        strncpy(m_refStr,"1,2,3,4,2,1,5,6,2,1,2,3,7,6,3,2,1,2,3,6",sizeof(m_refStr)-1);
        m_dirty=true;
    }
    ImGui::PopStyleColor();

    ImGui::Spacing();

    static const char* TABS[] = {"FIFO","LRU","Optimal","Clock","Compare"};
    static const char* EXTRA_HEADERS[] = {
        "FIFO Queue (front = next victim)",
        "LRU Stack (bottom = least recently used)",
        "Next Use Distance",
        "Clock State",
        ""
    };
    if (ImGui::BeginTabBar("##vm_tabs")) {
        for (int i=0;i<5;i++) {
            if (ImGui::BeginTabItem(TABS[i])) {
                if (m_activeTab!=i) { m_activeTab=i; m_dirty=true; }
                ImGui::EndTabItem();
            }
        }
        ImGui::EndTabBar();
    }

    if (m_dirty) Recompute();
    ImGui::Spacing();

    if (m_activeTab==4) { RenderCompare(); return; }

    // Stats cards
    struct Card { const char* lbl; char val[32]; };
    Card cards[3];
    snprintf(cards[0].val,32,"%d",m_result.pageFaults); cards[0].lbl="Page Faults";
    snprintf(cards[1].val,32,"%d",m_result.hits);       cards[1].lbl="Hits";
    snprintf(cards[2].val,32,"%.1f%%",m_result.faultRate); cards[2].lbl="Fault Rate";
    float cw=(ImGui::GetContentRegionAvail().x-20.f)/3.f;
    for (int i=0;i<3;i++) {
        ImGui::PushStyleColor(ImGuiCol_ChildBg, Theme::CARD2);
        ImGui::BeginChild(("##vsc"+std::to_string(i)).c_str(),{cw,72.f},false);
        ImGui::PushStyleColor(ImGuiCol_Text,Theme::TEXT_DIM);
        ImGui::TextUnformatted(cards[i].lbl);
        ImGui::PopStyleColor();
        ImGui::PushStyleColor(ImGuiCol_Text,Theme::TEXT_BRIGHT);
        ImGui::SetWindowFontScale(1.35f);
        ImGui::TextUnformatted(cards[i].val);
        ImGui::SetWindowFontScale(1.f);
        ImGui::PopStyleColor();
        ImGui::EndChild();
        ImGui::PopStyleColor();
        if(i<2) ImGui::SameLine(0,8);
    }
    ImGui::Spacing();
    RenderTable(m_result, EXTRA_HEADERS[m_activeTab]);
}
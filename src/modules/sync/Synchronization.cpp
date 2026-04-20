#include "Synchronization.h"
#include "../../Theme.h"
#include "imgui.h"
#include <cstdio>

// ─────────────────────────────────────────────────────────────────────────────
SynchronizationModule::SynchronizationModule() { RunProducerConsumer(); }

static void addEvent(std::vector<SyncEvent>& log, int step,
    const char* actor, const char* icon, const char* action, ImVec4 col) {
    log.push_back({step, actor, icon, action, col});
}

// ── Producer-Consumer ─────────────────────────────────────────────────────────
void SynchronizationModule::RunProducerConsumer() {
    m_log.clear();
    int buf = m_pcBufferSize;
    int items = m_pcItems;
    int step = 1;
    int empty = buf, full = 0;
    std::vector<int> buffer;

    auto S = [&](const char* a, const char* ic, const char* msg, ImVec4 c) {
        addEvent(m_log, step++, a, ic, msg, c);
    };

    char tmp[128];
    snprintf(tmp,sizeof(tmp),"[System] Starting Producer-Consumer \xe2\x80\x94 mutex + 2 semaphores (empty=%d, full=0), buffer=%d",buf,buf);
    S(tmp,"","",Theme::TEXT_DIM);

    for (int i=1;i<=items;i++) {
        // Producer
        snprintf(tmp,sizeof(tmp),"sem_wait(empty) \xe2\x80\x94 PASSED (empty=%d)",empty-1);
        empty--;
        S("Producer","\xe2\x9c\x85",tmp,Theme::GREEN);
        S("Producer","\xf0\x9f\x94\x92","mutex.lock() \xe2\x80\x94 ACQUIRED",Theme::ORANGE);

        // Consumer check BEFORE produce (if full==0, blocks)
        if (full==0 && i>1) {
            snprintf(tmp,sizeof(tmp),"sem_wait(full) \xe2\x80\x94 BLOCKED (full=0, buffer empty)");
            S("Consumer","\xf0\x9f\x94\x92",tmp,Theme::RED);
        }

        buffer.push_back(i);
        snprintf(tmp,sizeof(tmp),"Produced item %d \xe2\x86\x92 buffer [%d]",i,i);
        S("Producer","\xf0\x9f\x93\xa6",tmp,Theme::TEXT);
        S("Producer","\xf0\x9f\x94\x93","mutex.unlock() \xe2\x80\x94 RELEASED",Theme::YELLOW);
        full++;
        snprintf(tmp,sizeof(tmp),"sem_signal(full) \xe2\x80\x94 full=%d",full);
        S("Producer","\xf0\x9f\x4e\x89",tmp,Theme::CYAN);

        // Consumer
        snprintf(tmp,sizeof(tmp),"sem_wait(full) \xe2\x80\x94 PASSED (full=%d)",full-1);
        full--;
        S("Consumer","\xe2\x9c\x85",tmp,Theme::GREEN);
        S("Consumer","\xf0\x9f\x94\x92","mutex.lock() \xe2\x80\x94 ACQUIRED",Theme::ORANGE);
        buffer.pop_back();
        snprintf(tmp,sizeof(tmp),"Consumed item %d \xe2\x86\x90 buffer []",i);
        S("Consumer","\xf0\x9f\x96\xa5",tmp,Theme::TEXT);
        S("Consumer","\xf0\x9f\x94\x93","mutex.unlock() \xe2\x80\x94 RELEASED",Theme::YELLOW);
        empty++;
        snprintf(tmp,sizeof(tmp),"sem_signal(empty) \xe2\x80\x94 empty=%d",empty);
        S("Consumer","\xf0\x9f\x4e\x89",tmp,Theme::CYAN);
    }
}

// ── Readers-Writers ───────────────────────────────────────────────────────────
void SynchronizationModule::RunReadersWriters() {
    m_log.clear();
    char tmp[128];
    int step=1;
    auto S=[&](const char* a,const char* ic,const char* msg,ImVec4 c){
        addEvent(m_log,step++,a,ic,msg,c);
    };
    S("[System]","","Starting Readers-Writers \xe2\x80\x94 mutex + readCount + writeLock",Theme::TEXT_DIM);
    int readers=m_rwReaders, writers=m_rwWriters;
    int rc=0;
    // Interleave readers and writers
    for (int w=0;w<writers;w++) {
        char wr[8]; snprintf(wr,sizeof(wr),"W%d",w);
        snprintf(tmp,sizeof(tmp),"%s: writeLock.wait() \xe2\x80\x94 ACQUIRED",wr);
        S(wr,"\xf0\x9f\x94\x92",tmp,Theme::ORANGE);
        for (int r=0;r<readers;r++) {
            char rd[8]; snprintf(rd,sizeof(rd),"R%d",r);
            snprintf(tmp,sizeof(tmp),"%s: mutex.wait() \xe2\x80\x94 ACQUIRED",rd);
            S(rd,"\xe2\x9c\x85",tmp,Theme::GREEN);
            rc++;
            snprintf(tmp,sizeof(tmp),"%s: readCount=%d, %s",rd,rc,rc==1?"writeLock HELD":"can share");
            S(rd,"\xf0\x9f\x93\x96",tmp,Theme::TEXT_DIM);
            snprintf(tmp,sizeof(tmp),"%s: mutex.signal()",rd);
            S(rd,"\xf0\x9f\x94\x93",tmp,Theme::YELLOW);
            snprintf(tmp,sizeof(tmp),"%s: reading... done. mutex.wait()",rd);
            S(rd,"\xf0\x9f\x93\x96",tmp,Theme::TEXT_DIM);
            rc--;
            if (rc==0) {
                snprintf(tmp,sizeof(tmp),"%s: last reader \xe2\x80\x94 writeLock.signal()",rd);
                S(rd,"\xf0\x9f\x4e\x89",tmp,Theme::CYAN);
            }
        }
        snprintf(tmp,sizeof(tmp),"%s: writing... writeLock.signal()",wr);
        S(wr,"\xe2\x9c\x8f",tmp,Theme::BLUE);
    }
}

// ── Dining Philosophers ───────────────────────────────────────────────────────
void SynchronizationModule::RunDiningPhilosophers() {
    m_log.clear();
    int n = m_dpPhilos;
    char tmp[128];
    int step=1;
    auto S=[&](const char* a,const char* ic,const char* msg,ImVec4 c){
        addEvent(m_log,step++,a,ic,msg,c);
    };
    snprintf(tmp,sizeof(tmp),"Starting Dining Philosophers \xe2\x80\x94 %d philosophers, %d forks",n,n);
    S("[System]","",tmp,Theme::TEXT_DIM);

    // Simulate one round with resource ordering (odd picks right first to avoid deadlock)
    for (int i=0;i<n;i++) {
        char ph[8]; snprintf(ph,sizeof(ph),"P%d",i);
        snprintf(tmp,sizeof(tmp),"%s: thinking...",ph);
        S(ph,"\xf0\x9f\xa4\x94",tmp,Theme::TEXT_DIM);

        int left=i, right=(i+1)%n;
        int first = (i%2==0)?left:right;
        int second= (i%2==0)?right:left;

        snprintf(tmp,sizeof(tmp),"%s: picking up fork[%d] (left)",ph,first);
        S(ph,"\xf0\x9f\x8d\xb4",tmp,Theme::ORANGE);
        snprintf(tmp,sizeof(tmp),"%s: picking up fork[%d] (right)",ph,second);
        S(ph,"\xf0\x9f\x8d\xb4",tmp,Theme::ORANGE);
        snprintf(tmp,sizeof(tmp),"%s: eating...",ph);
        S(ph,"\xf0\x9f\x8d\x9d",tmp,Theme::GREEN);
        snprintf(tmp,sizeof(tmp),"%s: putting down fork[%d], fork[%d]",ph,first,second);
        S(ph,"\xf0\x9f\x8d\xb4",tmp,Theme::YELLOW);
    }
}

// ── Sleeping Barber ───────────────────────────────────────────────────────────
void SynchronizationModule::RunSleepingBarber() {
    m_log.clear();
    int chairs=m_sbChairs, customers=m_sbCustomers;
    char tmp[128];
    int step=1;
    auto S=[&](const char* a,const char* ic,const char* msg,ImVec4 c){
        addEvent(m_log,step++,a,ic,msg,c);
    };
    snprintf(tmp,sizeof(tmp),"Starting Sleeping Barber \xe2\x80\x94 %d waiting chairs",chairs);
    S("[System]","",tmp,Theme::TEXT_DIM);
    S("Barber","\xf0\x9f\x92\x88","Barber sleeping... waiting for customers",Theme::BLUE);

    int waiting=0;
    for (int c=1;c<=customers;c++) {
        char cu[12]; snprintf(cu,sizeof(cu),"Customer%d",c);
        if (waiting >= chairs) {
            snprintf(tmp,sizeof(tmp),"%s: no chair available (waiting=%d) \xe2\x80\x94 leaving",cu,waiting);
            S(cu,"\xf0\x9f\x9a\xaa",tmp,Theme::RED);
            continue;
        }
        waiting++;
        snprintf(tmp,sizeof(tmp),"%s: sits in waiting room (waiting=%d)",cu,waiting);
        S(cu,"\xf0\x9f\xaa\x91",tmp,Theme::TEXT_DIM);
        if (waiting==1) {
            S("Barber","\xf0\x9f\x92\xa1","Barber wakes up!",Theme::YELLOW);
        }
        waiting--;
        snprintf(tmp,sizeof(tmp),"Cutting hair for %s...",cu);
        S("Barber","\xf0\x9f\x92\x88",tmp,Theme::GREEN);
        snprintf(tmp,sizeof(tmp),"%s: haircut done \xf0\x9f\x98\x8a",cu);
        S(cu,"\xe2\x9c\x85",tmp,Theme::GREEN);
    }
    if (waiting==0) {
        S("Barber","\xf0\x9f\x92\xa4","No more customers \xe2\x80\x94 back to sleep",Theme::TEXT_DIM);
    }
}

// ── Event Log ─────────────────────────────────────────────────────────────────
void SynchronizationModule::RenderEventLog() {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, Theme::CARD2);
    ImGui::BeginChild("##evlog", {0,0}, false);
    for (auto& e : m_log) {
        if (e.step==1 && e.actor.find("[System]")!=std::string::npos) {
            ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_DIM);
            ImGui::TextUnformatted(e.action.c_str());
            ImGui::PopStyleColor();
            continue;
        }
        ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_DIM);
        ImGui::Text("[%04d]", e.step);
        ImGui::PopStyleColor();
        ImGui::SameLine(0,6);
        // Actor badge
        const char* actor = e.actor.c_str();
        ImVec4 ac = (e.actor.find("Producer")!=std::string::npos)?Theme::ORANGE:
                    (e.actor.find("Consumer")!=std::string::npos)?Theme::CYAN:
                    (e.actor.find("Barber")  !=std::string::npos)?Theme::PURPLE:Theme::BLUE;
        ImGui::PushStyleColor(ImGuiCol_Text, ac);
        ImGui::Text("[%s]", actor);
        ImGui::PopStyleColor();
        ImGui::SameLine(0,6);
        if (!e.icon.empty()) {
            ImGui::TextUnformatted(e.icon.c_str()); ImGui::SameLine(0,4);
        }
        ImGui::PushStyleColor(ImGuiCol_Text, e.color);
        ImGui::TextUnformatted(e.action.c_str());
        ImGui::PopStyleColor();
    }
    ImGui::EndChild();
    ImGui::PopStyleColor();
}

// ── PC Tab ───────────────────────────────────────────────────────────────────
void SynchronizationModule::RenderPCTab() {
    ImGui::Spacing();
    ImGui::PushStyleColor(ImGuiCol_ChildBg, Theme::CARD);
    ImGui::BeginChild("##pc_desc", {0,58.f}, false);
    ImGui::Spacing();
    ImGui::SetCursorPosX(12.f);
    ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_DIM);
    ImGui::TextUnformatted("Primitives: mutex (buffer access) + semaphore empty (tracks empty slots) + semaphore full (tracks filled slots)");
    ImGui::SetCursorPosX(12.f);
    ImGui::TextUnformatted("Producer waits on empty, locks mutex, adds item, unlocks, signals full. Consumer waits on full, locks mutex, removes item, unlocks, signals empty.");
    ImGui::PopStyleColor();
    ImGui::EndChild();
    ImGui::PopStyleColor();
    ImGui::Spacing();
    // Legend
    struct LegItem { const char* label; ImVec4 col; };
    LegItem lig[] = {{"BLOCKED",Theme::RED},{"ACQUIRED / PASSED",Theme::GREEN},{"RELEASED",Theme::YELLOW},{"sem_signal",Theme::CYAN}};
    for (auto& l:lig) {
        ImGui::PushStyleColor(ImGuiCol_Text,l.col);
        ImGui::Bullet();
        ImGui::PopStyleColor();
        ImGui::SameLine(0,4);
        ImGui::PushStyleColor(ImGuiCol_Text,l.col);
        ImGui::TextUnformatted(l.label);
        ImGui::PopStyleColor();
        ImGui::SameLine(0,18);
    }
    ImGui::Spacing();
    RenderEventLog();
}

// ── Main render ───────────────────────────────────────────────────────────────
void SynchronizationModule::Render() {
    ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_BRIGHT);
    ImGui::SetWindowFontScale(1.5f);
    ImGui::TextUnformatted("Synchronization Playground");
    ImGui::SetWindowFontScale(1.f);
    ImGui::PopStyleColor();
    ImGui::Spacing();

    static const char* TABS[] = {"Producer-Consumer","Readers-Writers","Dining Philosophers","Sleeping Barber"};
    if (ImGui::BeginTabBar("##sync_tabs")) {
        for (int i=0;i<4;i++) {
            if (ImGui::BeginTabItem(TABS[i])) {
                if (m_activeTab!=i) { m_activeTab=i; }
                ImGui::EndTabItem();
            }
        }
        ImGui::EndTabBar();
    }
    ImGui::Spacing();

    // Controls per tab
    ImGui::PushItemWidth(80);
    bool rerun = false;
    switch (m_activeTab) {
    case 0:
        ImGui::Text("Buffer Size"); ImGui::SameLine();
        if (ImGui::InputInt("##bs",&m_pcBufferSize)) { m_pcBufferSize=std::max(1,m_pcBufferSize); rerun=true; }
        ImGui::SameLine(0,12); ImGui::Text("Items"); ImGui::SameLine();
        if (ImGui::InputInt("##bi",&m_pcItems)) { m_pcItems=std::max(1,m_pcItems); rerun=true; }
        ImGui::SameLine(0,12);
        ImGui::PushStyleColor(ImGuiCol_Button, Theme::BLUE);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Theme::BLUE_HOVER);
        if (ImGui::Button("Run",{60,0})||rerun) RunProducerConsumer();
        ImGui::PopStyleColor(2);
        ImGui::Spacing();
        RenderPCTab();
        break;
    case 1:
        ImGui::Text("Readers"); ImGui::SameLine();
        if (ImGui::InputInt("##rr",&m_rwReaders)) { m_rwReaders=std::max(1,m_rwReaders); rerun=true; }
        ImGui::SameLine(0,12); ImGui::Text("Writers"); ImGui::SameLine();
        if (ImGui::InputInt("##rw",&m_rwWriters)) { m_rwWriters=std::max(1,m_rwWriters); rerun=true; }
        ImGui::SameLine(0,12);
        ImGui::PushStyleColor(ImGuiCol_Button, Theme::BLUE);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Theme::BLUE_HOVER);
        if (ImGui::Button("Run",{60,0})||rerun) RunReadersWriters();
        ImGui::PopStyleColor(2);
        ImGui::Spacing(); RenderEventLog();
        break;
    case 2:
        ImGui::Text("Philosophers"); ImGui::SameLine();
        if (ImGui::InputInt("##dp",&m_dpPhilos)) { m_dpPhilos=std::max(2,std::min(8,m_dpPhilos)); rerun=true; }
        ImGui::SameLine(0,12);
        ImGui::PushStyleColor(ImGuiCol_Button, Theme::BLUE);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Theme::BLUE_HOVER);
        if (ImGui::Button("Run",{60,0})||rerun) RunDiningPhilosophers();
        ImGui::PopStyleColor(2);
        ImGui::Spacing(); RenderEventLog();
        break;
    case 3:
        ImGui::Text("Chairs"); ImGui::SameLine();
        if (ImGui::InputInt("##sc",&m_sbChairs)) { m_sbChairs=std::max(1,m_sbChairs); rerun=true; }
        ImGui::SameLine(0,12); ImGui::Text("Customers"); ImGui::SameLine();
        if (ImGui::InputInt("##scu",&m_sbCustomers)) { m_sbCustomers=std::max(1,m_sbCustomers); rerun=true; }
        ImGui::SameLine(0,12);
        ImGui::PushStyleColor(ImGuiCol_Button, Theme::BLUE);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Theme::BLUE_HOVER);
        if (ImGui::Button("Run",{60,0})||rerun) RunSleepingBarber();
        ImGui::PopStyleColor(2);
        ImGui::Spacing(); RenderEventLog();
        break;
    }
    ImGui::PopItemWidth();
}
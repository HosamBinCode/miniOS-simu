#pragma once
#include "imgui.h"
#include <vector>
#include <string>

struct SyncEvent {
    int    step;
    std::string actor;   // "Producer","Consumer","P0","P1"...
    std::string icon;    // emoji
    std::string action;  // "sem_wait(empty) — PASSED"
    ImVec4 color;
};

class SynchronizationModule {
public:
    SynchronizationModule();
    void Render();

private:
    void RunProducerConsumer();
    void RunReadersWriters();
    void RunDiningPhilosophers();
    void RunSleepingBarber();

    void RenderEventLog();
    void RenderPCTab();
    void RenderRWTab();
    void RenderDPTab();
    void RenderSBTab();

    // Common state
    std::vector<SyncEvent> m_log;
    int m_activeTab = 0;

    // Producer-Consumer
    int m_pcBufferSize  = 3;
    int m_pcItems       = 3;
    int m_pcSpeed       = 1;

    // Readers-Writers
    int m_rwReaders  = 3;
    int m_rwWriters  = 2;

    // Dining Philosophers
    int m_dpPhilos   = 5;

    // Sleeping Barber
    int m_sbChairs   = 3;
    int m_sbCustomers= 6;
};
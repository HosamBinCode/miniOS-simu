#pragma once
#include "imgui.h"
#include <vector>
#include <string>

constexpr int MAX_PROCS = 8;
constexpr int MAX_RES   = 4;

struct BankersState {
    int numProcs = 5;
    int numRes   = 3;
    int alloc[MAX_PROCS][MAX_RES]    = {};
    int maxReq[MAX_PROCS][MAX_RES]   = {};
    int available[MAX_RES]           = {};
    // computed
    int need[MAX_PROCS][MAX_RES]     = {};
};

struct BankersResult {
    bool safe = false;
    std::vector<int> sequence;
    struct Round {
        int work[MAX_RES];
        struct ProcCheck {
            int pid;
            bool canRun;
            int need[MAX_RES];
            int work[MAX_RES];
        };
        std::vector<ProcCheck> checks;
        int chosen = -1;
        int newWork[MAX_RES];
    };
    std::vector<Round> rounds;
};

class DeadlockModule {
public:
    DeadlockModule();
    void Render();

private:
    BankersResult RunBankers(const BankersState& s);
    void RenderBankersTab();
    void RenderRAGTab();
    void ComputeNeed();

    BankersState m_state;
    BankersResult m_result;
    bool m_dirty = true;
    int  m_activeTab = 1; // 0=RAG 1=Banker's
};
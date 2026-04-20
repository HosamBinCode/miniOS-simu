#pragma once
#include "imgui.h"
#include <vector>
#include <string>

struct MemBlock {
    int  address;
    int  size;
    int  pid;      // -1 = free
    bool isFree() const { return pid < 0; }
};

struct AllocResult {
    std::vector<MemBlock> blocks;
    int holeUsed   = -1;  // index of hole chosen
    int leftover   = 0;
};

class MemoryMgmtModule {
public:
    MemoryMgmtModule();
    void Render();

private:
    AllocResult FirstFit(const std::vector<MemBlock>& mem, int size, int pid);
    AllocResult BestFit (const std::vector<MemBlock>& mem, int size, int pid);
    AllocResult WorstFit(const std::vector<MemBlock>& mem, int size, int pid);
    void Compact();

    void RenderMemoryBar(const std::vector<MemBlock>& mem, float barH=36.f);
    void RenderStats();
    void RenderCompare();

    std::vector<MemBlock> m_mem;
    int  m_allocSize    = 100;
    int  m_allocAlgo    = 0;   // 0=FF 1=BF 2=WF
    int  m_nextPid      = 5;
    bool m_showCompare  = false;
};
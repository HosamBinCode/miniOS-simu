#pragma once
#include "imgui.h"
#include <vector>
#include <string>

struct VMStep {
    int ref;
    std::vector<int> frames;
    bool fault;
    int victim;
    std::string extra;
};

struct VMResult {
    std::vector<VMStep> steps;
    int pageFaults = 0;
    int hits = 0;
    float faultRate = 0;
};

class VirtualMemoryModule {
public:
    VirtualMemoryModule();
    void Render();

private:
    VMResult RunFIFO(const std::vector<int>& refs, int nf);
    VMResult RunLRU(const std::vector<int>& refs, int nf);
    VMResult RunOptimal(const std::vector<int>& refs, int nf);
    VMResult RunClock(const std::vector<int>& refs, int nf);
    void RenderTable(const VMResult& r, const char* extraHeader);
    void RenderCompare();
    void Recompute();

    char m_refStr[512];
    std::vector<int> m_refs;
    int m_frames = 3;
    int m_activeTab = 0;
    VMResult m_result;
    bool m_dirty = true;
};
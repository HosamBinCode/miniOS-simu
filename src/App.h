#pragma once
#include "imgui.h"
#include "modules/ProcessThread.h"
#include "modules/cpu/CPUScheduling.h"
#include "modules/sync/Synchronization.h"
#include "modules/deadlock/Deadlock.h"
#include "modules/memory/MemoryMgmt.h"
#include "modules/vm/VirtualMemory.h"
#include "modules/fs/FileSystem.h"
#include "modules/io/IOSystem.h"

class App {
public:
    App();
    void Render();

private:
    void RenderSidebar();
    void RenderMain();

    int   m_activeModule = 0;  // 0-7

    ProcessThreadModule  m_procThread;
    CPUSchedulingModule  m_cpuSched;
    SynchronizationModule m_sync;
    DeadlockModule       m_deadlock;
    MemoryMgmtModule     m_memMgmt;
    VirtualMemoryModule  m_virtMem;
    FileSystemModule     m_fileSystem;
    IOSystemModule       m_ioSystem;
};
#pragma once
#include "imgui.h"
#include <vector>
#include <string>
#include <map>

// ── In-memory FS node ─────────────────────────────────────────────────────────
struct FSNode {
    bool isDir = false;
    std::string name;
    std::string content;
    std::vector<FSNode> children;
    int size() const { return (int)content.size(); }
};

// ── Block I/O Analyzer ───────────────────────────────────────────────────────
struct BlockIOResult {
    int reads  = 0;
    int writes = 0;
    int total()  const { return reads+writes; }
    std::vector<std::string> steps;
};

class FileSystemModule {
public:
    FileSystemModule();
    void Render();

private:
    // Terminal
    void ExecCommand(const std::string& cmd);
    FSNode* FindNode(const std::string& path);
    std::string m_cwd;
    FSNode      m_root;
    std::vector<std::string> m_termHistory;
    char m_inputBuf[256] = {};
    bool m_scrollToBottom = false;

    // Block I/O
    void ComputeBlockIO();
    BlockIOResult ContiguousIO(int n, const std::string& op, int pos);
    BlockIOResult LinkedIO    (int n, const std::string& op, int pos, bool hasTail);
    BlockIOResult IndexedIO   (int n, const std::string& op, int pos);

    int  m_fileSize   = 100;
    int  m_position   = 50;
    bool m_hasTail    = false;
    int  m_activeOp   = 1;  // 0=InsBegin 1=InsMid 2=InsEnd 3=RemBegin 4=RemMid 5=RemEnd
    int  m_activeTab  = 0;  // 0=Terminal 1=Block I/O

    BlockIOResult m_resContiguous;
    BlockIOResult m_resLinked;
    BlockIOResult m_resIndexed;
    bool m_bioDirty = true;
};
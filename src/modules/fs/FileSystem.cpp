#include "FileSystem.h"
#include "../../Theme.h"
#include "imgui.h"
#include <sstream>
#include <algorithm>
#include <cstring>
#include <cstdio>

// ─────────────────────────────────────────────────────────────────────────────
FileSystemModule::FileSystemModule() {
    m_root.isDir = true;
    m_root.name  = "/";
    m_cwd = "/";
    m_termHistory.push_back("Mini File System v1.0 — Type 'help' for commands.");
    ComputeBlockIO();
}

// ── Path helpers ──────────────────────────────────────────────────────────────
static std::vector<std::string> splitPath(const std::string& p) {
    std::vector<std::string> parts;
    std::stringstream ss(p);
    std::string tok;
    while (std::getline(ss,tok,'/')) if(!tok.empty()) parts.push_back(tok);
    return parts;
}

FSNode* FileSystemModule::FindNode(const std::string& path) {
    std::string ap = path;
    if (ap.empty() || ap[0]!='/') {
        ap = (m_cwd=="/")? "/"+path : m_cwd+"/"+path;
    }
    if (ap=="/") return &m_root;
    auto parts = splitPath(ap);
    FSNode* cur = &m_root;
    for (auto& p : parts) {
        bool found=false;
        for (auto& c : cur->children) {
            if (c.name==p) { cur=&c; found=true; break; }
        }
        if (!found) return nullptr;
    }
    return cur;
}

// ── Command execution ─────────────────────────────────────────────────────────
void FileSystemModule::ExecCommand(const std::string& cmdline) {
    if (cmdline.empty()) return;
    std::string prompt = (m_cwd=="/")?"minifs:/$":"minifs:"+m_cwd+"$";
    m_termHistory.push_back(prompt+" "+cmdline);

    std::istringstream ss(cmdline);
    std::string cmd;
    ss >> cmd;

    if (cmd=="help") {
        m_termHistory.push_back("ls, mkdir, cd, create, write, cat, rm, rename, pwd, format, help");
    }
    else if (cmd=="pwd") {
        m_termHistory.push_back(m_cwd);
    }
    else if (cmd=="ls") {
        FSNode* cur = FindNode(m_cwd);
        if (!cur || !cur->isDir) { m_termHistory.push_back("Not a directory"); return; }
        if (cur->children.empty()) { m_termHistory.push_back("(empty)"); return; }
        for (auto& c : cur->children) {
            if (c.isDir) m_termHistory.push_back("[DIR]  "+c.name);
            else {
                char s[64]; snprintf(s,sizeof(s),"[FILE] %s (%dB)",c.name.c_str(),c.size());
                m_termHistory.push_back(s);
            }
        }
    }
    else if (cmd=="mkdir") {
        std::string name; ss>>name;
        if (name.empty()) { m_termHistory.push_back("Usage: mkdir <name>"); return; }
        FSNode* cur = FindNode(m_cwd);
        for (auto& c:cur->children) if(c.name==name){m_termHistory.push_back("Already exists");return;}
        FSNode d; d.isDir=true; d.name=name;
        cur->children.push_back(d);
        m_termHistory.push_back("Created directory: "+name);
    }
    else if (cmd=="cd") {
        std::string path; ss>>path;
        if (path==".."||path=="..") {
            if (m_cwd=="/") return;
            auto p=splitPath(m_cwd); p.pop_back();
            m_cwd="/"; for(auto& x:p) m_cwd+=(x+"/");
            if (m_cwd.size()>1) m_cwd.pop_back();
            m_termHistory.push_back(m_cwd);
            return;
        }
        if (path=="/") { m_cwd="/"; m_termHistory.push_back("/"); return; }
        std::string ap=(path[0]=='/')?path:((m_cwd=="/")?"/"+path:m_cwd+"/"+path);
        FSNode* n=FindNode(ap);
        if (!n||!n->isDir) { m_termHistory.push_back("No such directory: "+path); return; }
        m_cwd=ap;
        m_termHistory.push_back(m_cwd);
    }
    else if (cmd=="create") {
        std::string name; ss>>name;
        if (name.empty()) { m_termHistory.push_back("Usage: create <name>"); return; }
        FSNode* cur=FindNode(m_cwd);
        for(auto& c:cur->children) if(c.name==name){m_termHistory.push_back("Already exists");return;}
        FSNode f; f.isDir=false; f.name=name;
        cur->children.push_back(f);
        m_termHistory.push_back("Created file: "+name);
    }
    else if (cmd=="write") {
        std::string name; ss>>name;
        std::string rest;
        std::getline(ss,rest);
        if (!rest.empty()&&rest[0]==' ') rest=rest.substr(1);
        if (!rest.empty()&&rest[0]=='"') {
            rest=rest.substr(1);
            if (!rest.empty()&&rest.back()=='"') rest.pop_back();
        }
        FSNode* n = FindNode((m_cwd=="/")?"/"+name:m_cwd+"/"+name);
        if (!n||n->isDir) { m_termHistory.push_back("No such file: "+name); return; }
        n->content = rest;
        char s[64]; snprintf(s,sizeof(s),"Written %d bytes to %s",(int)rest.size(),name.c_str());
        m_termHistory.push_back(s);
    }
    else if (cmd=="cat") {
        std::string name; ss>>name;
        FSNode* n=FindNode((m_cwd=="/")?"/"+name:m_cwd+"/"+name);
        if (!n||n->isDir) { m_termHistory.push_back("No such file: "+name); return; }
        m_termHistory.push_back("\""+n->content+"\"");
    }
    else if (cmd=="rm") {
        std::string name; ss>>name;
        FSNode* cur=FindNode(m_cwd);
        auto& ch=cur->children;
        auto it=std::find_if(ch.begin(),ch.end(),[&](auto& c){return c.name==name;});
        if (it==ch.end()) { m_termHistory.push_back("No such file: "+name); return; }
        ch.erase(it);
        m_termHistory.push_back("Removed: "+name);
    }
    else if (cmd=="rename") {
        std::string o,n; ss>>o>>n;
        FSNode* cur=FindNode(m_cwd);
        for(auto& c:cur->children) {
            if(c.name==o) { c.name=n; m_termHistory.push_back("Renamed "+o+" → "+n); return; }
        }
        m_termHistory.push_back("Not found: "+o);
    }
    else if (cmd=="format") {
        m_root.children.clear();
        m_cwd="/";
        m_termHistory.push_back("File system formatted.");
    }
    else {
        m_termHistory.push_back("Unknown command: "+cmd);
    }
    m_scrollToBottom=true;
}

// ── Block I/O calculations ────────────────────────────────────────────────────
BlockIOResult FileSystemModule::ContiguousIO(int n, const std::string& op, int pos) {
    BlockIOResult r;
    if (op=="InsBegin") {
        r.reads  = n;
        r.writes = n+1;
        r.steps.push_back("Read "+std::to_string(n)+" blocks [pos 0.."+std::to_string(n-1)+"] into memory: "+std::to_string(n)+" reads");
        r.steps.push_back("Write "+std::to_string(n)+" blocks back shifted one position right: "+std::to_string(n)+" writes");
        r.steps.push_back("Write the new block at position 0: 1 write");
    } else if (op=="InsMid") {
        int tail=n-pos;
        r.reads  = tail;
        r.writes = tail+1;
        r.steps.push_back("Read "+std::to_string(tail)+" blocks [pos "+std::to_string(pos)+".."+std::to_string(n-1)+"] into memory: "+std::to_string(tail)+" reads");
        r.steps.push_back("Write "+std::to_string(tail)+" blocks back shifted one position right: "+std::to_string(tail)+" writes");
        r.steps.push_back("Write the new block at position "+std::to_string(pos)+": 1 write");
    } else if (op=="InsEnd") {
        r.reads=0; r.writes=1;
        r.steps.push_back("Append new block at the end: 1 write (no shifting needed)");
    } else if (op=="RemBegin") {
        r.reads=n-1; r.writes=n-1;
        r.steps.push_back("Read "+std::to_string(n-1)+" blocks [pos 1.."+std::to_string(n-1)+"] into memory: "+std::to_string(n-1)+" reads");
        r.steps.push_back("Write "+std::to_string(n-1)+" blocks back shifted one position left: "+std::to_string(n-1)+" writes");
    } else if (op=="RemMid") {
        int tail=n-pos-1;
        r.reads=tail; r.writes=tail;
        r.steps.push_back("Read "+std::to_string(tail)+" blocks after position "+std::to_string(pos)+": "+std::to_string(tail)+" reads");
        r.steps.push_back("Shift "+std::to_string(tail)+" blocks left: "+std::to_string(tail)+" writes");
    } else if (op=="RemEnd") {
        r.reads=0; r.writes=0;
        r.steps.push_back("Remove last block — no reads or writes needed (just update FCB size)");
    }
    return r;
}

BlockIOResult FileSystemModule::LinkedIO(int n, const std::string& op, int pos, bool hasTail) {
    BlockIOResult r;
    if (op=="InsBegin") {
        r.reads=0; r.writes=2;
        r.steps.push_back("Write new block (set next pointer to current head): 1 write");
        r.steps.push_back("Update FCB head pointer: 1 write (FCB in memory = 0 disk I/O, but head block requires a write to disk for pointer)");
    } else if (op=="InsMid") {
        r.reads=pos;
        r.writes=2;
        r.steps.push_back("Traverse "+std::to_string(pos)+" blocks from head to reach predecessor at position "+std::to_string(pos-1)+": "+std::to_string(pos)+" reads");
        r.steps.push_back("Write new block (next pointer → predecessor's old next): 1 write");
        r.steps.push_back("Update predecessor block's next pointer → new block: 1 write");
    } else if (op=="InsEnd") {
        if (hasTail) { r.reads=0; r.writes=2; r.steps.push_back("Tail pointer known (O(1) access): 1 read of tail, 1 write new block, 1 write tail pointer = 2 writes"); }
        else { r.reads=n; r.writes=2; r.steps.push_back("Traverse all "+std::to_string(n)+" blocks to reach tail: "+std::to_string(n)+" reads"); r.steps.push_back("Write new block + update tail's next pointer: 2 writes"); }
    } else if (op=="RemBegin") {
        r.reads=0; r.writes=1;
        r.steps.push_back("Update FCB head to second block: 1 write");
    } else if (op=="RemMid") {
        r.reads=pos; r.writes=1;
        r.steps.push_back("Traverse "+std::to_string(pos)+" blocks to reach predecessor: "+std::to_string(pos)+" reads");
        r.steps.push_back("Update predecessor's next pointer to skip removed block: 1 write");
    } else if (op=="RemEnd") {
        if (hasTail) { r.reads=0; r.writes=2; r.steps.push_back("Use tail pointer to find predecessor: 1 read of tail, 1 write to update tail pointer"); }
        else { r.reads=n; r.writes=1; r.steps.push_back("Traverse all "+std::to_string(n)+" blocks to find second-to-last: "+std::to_string(n)+" reads"); r.steps.push_back("Update that block's next to null: 1 write"); }
    }
    return r;
}

BlockIOResult FileSystemModule::IndexedIO(int n, const std::string& op, int pos) {
    (void)n; (void)pos;
    BlockIOResult r;
    if (op=="InsBegin"||op=="InsMid"||op=="InsEnd") {
        r.reads=0; r.writes=1;
        r.steps.push_back("Write new data block to disk: 1 write");
        r.steps.push_back("Update in-memory index block (insert pointer at correct position): 0 I/O");
    } else {
        r.reads=0; r.writes=0;
        r.steps.push_back("Update in-memory index block (remove pointer): 0 I/O");
        r.steps.push_back("Data block can be marked free (no I/O needed immediately)");
    }
    return r;
}

void FileSystemModule::ComputeBlockIO() {
    static const char* OPS[] = {"InsBegin","InsMid","InsEnd","RemBegin","RemMid","RemEnd"};
    std::string op = OPS[m_activeOp];
    m_resContiguous = ContiguousIO(m_fileSize, op, m_position);
    m_resLinked     = LinkedIO    (m_fileSize, op, m_position, m_hasTail);
    m_resIndexed    = IndexedIO   (m_fileSize, op, m_position);
    m_bioDirty=false;
}

// ── Render File Browser sidebar ───────────────────────────────────────────────
static void renderFSNode(FSNode* n, const std::string& indent="") {
    if (n->isDir) {
        ImGui::PushStyleColor(ImGuiCol_Text, Theme::BLUE);
        ImGui::Text("%s📁 %s/", indent.c_str(), n->name.c_str());
        ImGui::PopStyleColor();
        for (auto& c : n->children)
            renderFSNode(const_cast<FSNode*>(&c), indent+"  ");
    } else {
        char s[64]; snprintf(s,sizeof(s),"%s📄 %s (%dB)",indent.c_str(),n->name.c_str(),n->size());
        ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_DIM);
        ImGui::TextUnformatted(s);
        ImGui::PopStyleColor();
    }
}

// ── Main Render ───────────────────────────────────────────────────────────────
void FileSystemModule::Render() {
    ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_BRIGHT);
    ImGui::SetWindowFontScale(1.5f);
    ImGui::TextUnformatted("Mini File System");
    ImGui::SetWindowFontScale(1.f);
    ImGui::PopStyleColor();
    ImGui::Spacing();

    if (ImGui::BeginTabBar("##fs_tabs")) {
        if (ImGui::BeginTabItem("Terminal")) {
            if (m_activeTab!=0) m_activeTab=0;
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Block I/O Analyzer")) {
            if (m_activeTab!=1) m_activeTab=1;
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    ImGui::Spacing();

    // ── Terminal ─────────────────────────────────────────────────────────────
    if (m_activeTab==0) {
        float browserW = 200.f;
        float termW = ImGui::GetContentRegionAvail().x - browserW - 12.f;
        float availableHeight = ImGui::GetContentRegionAvail().y;
        float inputHeight = 38.f;
        float hintHeight = 32.f;
        float terminalHeight = availableHeight - inputHeight - hintHeight - 10.f;

        // Terminal output area (left) + file browser (right)
        ImGui::PushStyleColor(ImGuiCol_ChildBg, Theme::CARD2);
        ImGui::BeginChild("##term", {termW, terminalHeight}, false, ImGuiWindowFlags_HorizontalScrollbar);
        for (auto& line : m_termHistory) {
            if (line.find("minifs:")!=std::string::npos) {
                size_t dpos = line.find('$');
                if (dpos!=std::string::npos) {
                    ImGui::PushStyleColor(ImGuiCol_Text, Theme::GREEN);
                    ImGui::Text("%s$", line.substr(0,dpos).c_str());
                    ImGui::PopStyleColor();
                    ImGui::SameLine(0,0);
                    ImGui::TextUnformatted(line.substr(dpos+1).c_str());
                } else ImGui::TextUnformatted(line.c_str());
            } else {
                ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_DIM);
                ImGui::TextUnformatted(line.c_str());
                ImGui::PopStyleColor();
            }
        }
        if (m_scrollToBottom) { ImGui::SetScrollHereY(1.f); m_scrollToBottom=false; }
        ImGui::EndChild();
        ImGui::PopStyleColor();

        ImGui::SameLine(0,12);

        // File browser (right side)
        ImGui::PushStyleColor(ImGuiCol_ChildBg, Theme::CARD);
        ImGui::BeginChild("##browser", {browserW, terminalHeight}, false);
        ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_DIM);
        ImGui::TextUnformatted("File Browser");
        ImGui::PopStyleColor();
        ImGui::Separator();
        renderFSNode(&m_root);
        ImGui::EndChild();
        ImGui::PopStyleColor();

        // Input row (full width, always at bottom)
        ImGui::PushStyleColor(ImGuiCol_ChildBg, Theme::CARD2);
        ImGui::BeginChild("##input_row", {ImGui::GetContentRegionAvail().x, inputHeight}, false);
        ImGui::SetCursorPosY(6.f);
        ImGui::PushStyleColor(ImGuiCol_Text, Theme::GREEN);
        ImGui::TextUnformatted("$");
        ImGui::PopStyleColor();
        ImGui::SameLine(0,8);
        ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x - 50.f);
        ImGui::PushStyleColor(ImGuiCol_FrameBg, Theme::CARD);
        bool enter = ImGui::InputText("##cmd", m_inputBuf, sizeof(m_inputBuf),
            ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::PopStyleColor();
        ImGui::PopItemWidth();
        if (enter) {
            ExecCommand(m_inputBuf);
            m_inputBuf[0]='\0';
            ImGui::SetKeyboardFocusHere(-1);
        }
        ImGui::EndChild();
        ImGui::PopStyleColor();

        // Command hint (always visible)
        ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_DIM);
        ImGui::TextUnformatted("Commands: ls, mkdir <name>, cd <dir>, create <name>, write <file> <content>, cat <file>, rm <name>, rename <old> <new>, pwd, format, help");
        ImGui::PopStyleColor();
    }

    // ── Block I/O Analyzer (unchanged, same as before) ──────────────────────
    else {
        // Config
        ImGui::PushStyleColor(ImGuiCol_ChildBg, Theme::CARD);
        ImGui::BeginChild("##bio_cfg", {0, 120.f}, false);
        ImGui::Spacing();
        ImGui::SetCursorPosX(12.f);
        ImGui::TextUnformatted("Configuration");
        ImGui::Spacing();
        ImGui::SetCursorPosX(12.f);
        ImGui::Text("File size (blocks)"); ImGui::SameLine(0,8);
        ImGui::PushItemWidth(80);
        if (ImGui::InputInt("##fsize",&m_fileSize)) { m_fileSize=std::max(1,m_fileSize); m_bioDirty=true; }
        ImGui::SameLine(0,20);
        ImGui::Text("Position (for middle ops, 0-based)"); ImGui::SameLine(0,8);
        if (ImGui::InputInt("##fpos",&m_position)) { m_position=std::max(0,std::min(m_position,m_fileSize-1)); m_bioDirty=true; }
        ImGui::PopItemWidth();
        ImGui::Spacing();
        ImGui::SetCursorPosX(12.f);
        if (ImGui::Checkbox("Linked list has tail pointer (affects Insert at End cost)",&m_hasTail)) m_bioDirty=true;
        ImGui::EndChild();
        ImGui::PopStyleColor();
        ImGui::Spacing();

        // Operations
        ImGui::TextUnformatted("Operations");
        ImGui::Spacing();
        static const char* OP_LABELS[] = {"Insert at Beginning","Insert in Middle","Insert at End","Remove from Beginning","Remove from Middle","Remove from End"};
        static const int OP_COLS = 3;
        float btnW = (ImGui::GetContentRegionAvail().x - (OP_COLS-1)*8.f) / OP_COLS;
        for (int i=0;i<6;i++) {
            bool sel = (m_activeOp==i);
            if (sel) { ImGui::PushStyleColor(ImGuiCol_Button, Theme::BLUE); ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Theme::BLUE_HOVER); }
            else     { ImGui::PushStyleColor(ImGuiCol_Button, Theme::CARD2); ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Theme::CARD); }
            if (ImGui::Button(OP_LABELS[i], {btnW, 32.f})) { m_activeOp=i; m_bioDirty=true; }
            ImGui::PopStyleColor(2);
            if ((i%3)!=2) ImGui::SameLine(0,8);
        }

        ImGui::Spacing();
        // Assumptions
        ImGui::PushStyleColor(ImGuiCol_ChildBg, Theme::CARD);
        ImGui::BeginChild("##assumptions", {0, 110.f}, false);
        ImGui::Spacing();
        ImGui::SetCursorPosX(12.f);
        ImGui::TextUnformatted("Assumptions");
        ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_DIM);
        ImGui::SetCursorPosX(12.f);
        ImGui::Bullet(); ImGui::SameLine(); ImGui::TextUnformatted("The FCB (File Control Block) is already in memory — FCB reads/writes cost 0 disk I/O");
        ImGui::SetCursorPosX(12.f);
        ImGui::Bullet(); ImGui::SameLine(); ImGui::TextUnformatted("For indexed allocation the index block is already in memory — 0 extra disk I/O");
        ImGui::SetCursorPosX(12.f);
        ImGui::Bullet(); ImGui::SameLine(); ImGui::TextUnformatted("Only actual disk block reads and writes are counted");
        ImGui::SetCursorPosX(12.f);
        ImGui::Bullet(); ImGui::SameLine(); ImGui::TextUnformatted("Contiguous: required free space exists; blocks must shift for begin/middle operations");
        ImGui::SetCursorPosX(12.f);
        ImGui::Bullet(); ImGui::SameLine(); ImGui::TextUnformatted("Linked: traversal requires reading each block; pointer updates require writing the block");
        ImGui::PopStyleColor();
        ImGui::EndChild();
        ImGui::PopStyleColor();

        if (m_bioDirty) ComputeBlockIO();

        ImGui::Spacing();
        static const char* OP_NICE[] = {"Insert at Beginning","Insert in Middle","Insert at End","Remove from Beginning","Remove from Middle","Remove from End"};
        char resultTitle[80];
        snprintf(resultTitle,sizeof(resultTitle),"Results: %s  (n=%d, pos=%d)",OP_NICE[m_activeOp],m_fileSize,m_position);
        ImGui::PushStyleColor(ImGuiCol_ChildBg, Theme::CARD);
        ImGui::BeginChild("##bio_res", {0, 90.f}, false);
        ImGui::Spacing();
        ImGui::SetCursorPosX(12.f);
        ImGui::Text("%s", resultTitle);
        ImGui::Spacing();
        if (ImGui::BeginTable("##bio_tbl", 4, ImGuiTableFlags_Borders|ImGuiTableFlags_RowBg|ImGuiTableFlags_SizingFixedFit)) {
            ImGui::TableSetupColumn("Strategy", ImGuiTableColumnFlags_WidthFixed, 200.f);
            ImGui::TableSetupColumn("Reads",    ImGuiTableColumnFlags_WidthFixed, 80.f);
            ImGui::TableSetupColumn("Writes",   ImGuiTableColumnFlags_WidthFixed, 80.f);
            ImGui::TableSetupColumn("Total I/O",ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableHeadersRow();
            struct Row { const char* name; ImVec4 col; const BlockIOResult* r; };
            Row rows[] = {
                {"Contiguous",        Theme::ORANGE, &m_resContiguous},
                {"Linked",            Theme::CYAN,   &m_resLinked},
                {"Indexed (single-level)", Theme::PURPLE, &m_resIndexed},
            };
            for (auto& row : rows) {
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::GetWindowDrawList()->AddCircleFilled(
                    {ImGui::GetCursorScreenPos().x+6.f, ImGui::GetCursorScreenPos().y+8.f},
                    5.f, IM_COL32((int)(row.col.x*255),(int)(row.col.y*255),(int)(row.col.z*255),255));
                ImGui::SetCursorPosX(ImGui::GetCursorPosX()+16.f);
                ImGui::TextUnformatted(row.name);
                ImGui::TableNextColumn(); ImGui::Text("%d", row.r->reads);
                ImGui::TableNextColumn(); ImGui::Text("%d", row.r->writes);
                ImGui::TableNextColumn();
                ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_BRIGHT);
                ImGui::Text("%d", row.r->total());
                ImGui::PopStyleColor();
            }
            ImGui::EndTable();
        }
        ImGui::EndChild();
        ImGui::PopStyleColor();

        // I/O Comparison bar chart
        ImGui::Spacing();
        ImGui::TextUnformatted("I/O Comparison");
        ImGui::PushStyleColor(ImGuiCol_ChildBg, Theme::CARD);
        ImGui::BeginChild("##bio_chart", {0, 180.f}, false);
        ImDrawList* dl = ImGui::GetWindowDrawList();
        float px = ImGui::GetCursorScreenPos().x + 20.f;
        float py = ImGui::GetCursorScreenPos().y + 10.f;
        float chartW = ImGui::GetContentRegionAvail().x - 40.f;
        float chartH = 130.f;
        int maxTotal = std::max({m_resContiguous.total(), m_resLinked.total(), m_resIndexed.total(), 1});
        const BlockIOResult* res3[] = {&m_resContiguous, &m_resLinked, &m_resIndexed};
        static const ImVec4 COLS3[] = {Theme::ORANGE, Theme::CYAN, Theme::PURPLE};
        static const char* NAMES3[] = {"Contiguous","Linked","Indexed (single-level)"};
        float groupW = chartW / 3.f;
        float barW   = groupW * 0.55f;
        for (int i=0;i<3;i++) {
            float cx = px + i*groupW + groupW*0.5f;
            float rh = chartH * (float)res3[i]->reads  / maxTotal;
            float wh = chartH * (float)res3[i]->writes / maxTotal;
            float x0 = cx - barW*0.5f;
            float x1 = cx + barW*0.5f;
            dl->AddRectFilled({x0, py+chartH-rh-wh},{x1, py+chartH-rh},
                IM_COL32(240,100,160,200), 2.f);
            dl->AddRectFilled({x0, py+chartH-rh},{x1, py+chartH},
                IM_COL32(80,140,240,200), 2.f);
            ImVec2 ts = ImGui::CalcTextSize(NAMES3[i]);
            dl->AddText({cx-ts.x*0.5f, py+chartH+4.f}, IM_COL32(150,160,180,255), NAMES3[i]);
        }
        for (int t=0;t<=4;t++) {
            float y = py + chartH * (1.f - (float)t/4.f);
            dl->AddLine({px-15.f,y},{px+chartW,y}, IM_COL32(80,90,110,80));
            char v[8]; snprintf(v,sizeof(v),"%d",(int)(maxTotal*(float)t/4));
            dl->AddText({px-35.f, y-7.f}, IM_COL32(120,130,150,255), v);
        }
        float ly = py + chartH + 24.f;
        dl->AddRectFilled({px,ly},{px+12.f,ly+10.f}, IM_COL32(80,140,240,220), 2.f);
        dl->AddText({px+16.f,ly-1.f}, IM_COL32(180,190,200,255), "Reads");
        dl->AddRectFilled({px+80.f,ly},{px+92.f,ly+10.f}, IM_COL32(240,100,160,220), 2.f);
        dl->AddText({px+96.f,ly-1.f}, IM_COL32(180,190,200,255), "Writes");
        ImGui::Dummy({chartW, chartH+50.f});
        ImGui::EndChild();
        ImGui::PopStyleColor();

        // Step-by-step
        ImGui::Spacing();
        ImGui::TextUnformatted("Step-by-Step Explanations");
        ImGui::Spacing();
        struct StratInfo { const char* name; ImVec4 col; const BlockIOResult* r; const char* desc; };
        StratInfo strats[] = {
            {"Contiguous", Theme::ORANGE, &m_resContiguous,
             "Blocks are stored in consecutive disk locations. Fast sequential access but expensive insertions/removals due to block shifting."},
            {"Linked",     Theme::CYAN,   &m_resLinked,
             "Each block contains a pointer to the next block. No shifting needed, but traversal is required to reach a position."},
            {"Indexed (single-level)", Theme::PURPLE, &m_resIndexed,
             "An index block holds pointers to all data blocks. Constant-time access to any position via the index."},
        };
        for (int i=0;i<3;i++) {
            ImGui::PushStyleColor(ImGuiCol_ChildBg, Theme::CARD);
            char hdr[64]; snprintf(hdr,sizeof(hdr),"##sbs%d",i);
            ImGui::BeginChild(hdr, {0,0}, false);
            ImGui::Spacing();
            ImGui::SetCursorPosX(12.f);
            ImGui::GetWindowDrawList()->AddCircleFilled(
                {ImGui::GetCursorScreenPos().x+6.f, ImGui::GetCursorScreenPos().y+8.f},
                5.f, IM_COL32((int)(strats[i].col.x*255),(int)(strats[i].col.y*255),(int)(strats[i].col.z*255),255));
            ImGui::SetCursorPosX(ImGui::GetCursorPosX()+16.f);
            ImGui::PushStyleColor(ImGuiCol_Text, strats[i].col);
            ImGui::Text("%s", strats[i].name);
            ImGui::PopStyleColor();
            ImGui::SameLine(0,8);
            ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_DIM);
            ImGui::Text("— %d total I/O", strats[i].r->total());
            ImGui::PopStyleColor();
            ImGui::Spacing();
            ImGui::SetCursorPosX(14.f);
            ImGui::PushStyleColor(ImGuiCol_Text, Theme::TEXT_DIM);
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {0,2.f});
            ImGui::TextWrapped("%s", strats[i].desc);
            for (int s=0;s<(int)strats[i].r->steps.size();s++) {
                ImGui::SetCursorPosX(14.f);
                ImGui::Text("%d. %s", s+1, strats[i].r->steps[s].c_str());
            }
            ImGui::PopStyleVar();
            ImGui::Spacing();
            ImGui::SetCursorPosX(ImGui::GetContentRegionAvail().x - 200.f);
            ImGui::Text("Reads: %d | Writes: %d | Total: %d",
                strats[i].r->reads, strats[i].r->writes, strats[i].r->total());
            ImGui::PopStyleColor();
            ImGui::Spacing();
            ImGui::EndChild();
            ImGui::PopStyleColor();
            ImGui::Spacing();
        }
    }
}
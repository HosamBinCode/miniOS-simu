#pragma once
#include "imgui.h"

// ─────────────────────────────────────────────────────────────────────────────
//  Palette — matches the dark-blue UI from the screenshots
// ─────────────────────────────────────────────────────────────────────────────
namespace Theme {

// Base surfaces
constexpr ImVec4 BG          = {0.102f, 0.122f, 0.169f, 1.f};  // #1A1F2B  window bg
constexpr ImVec4 SIDEBAR     = {0.067f, 0.082f, 0.122f, 1.f};  // #111422  sidebar
constexpr ImVec4 CARD        = {0.122f, 0.157f, 0.212f, 1.f};  // #1F2836  card/panel
constexpr ImVec4 CARD2       = {0.094f, 0.122f, 0.173f, 1.f};  // #181F2C  inner card
constexpr ImVec4 BORDER      = {0.180f, 0.220f, 0.290f, 1.f};  // #2E384A  border

// Text
constexpr ImVec4 TEXT        = {0.898f, 0.910f, 0.922f, 1.f};  // #E5E8EB  primary
constexpr ImVec4 TEXT_DIM    = {0.502f, 0.569f, 0.663f, 1.f};  // #80919A  secondary
constexpr ImVec4 TEXT_BRIGHT = {1.000f, 1.000f, 1.000f, 1.f};  // #FFFFFF

// Accent colours
constexpr ImVec4 BLUE        = {0.231f, 0.510f, 0.965f, 1.f};  // #3B82F6
constexpr ImVec4 BLUE_HOVER  = {0.180f, 0.420f, 0.820f, 1.f};  // #2E6BD1
constexpr ImVec4 BLUE_DIM    = {0.231f, 0.510f, 0.965f, 0.25f};
constexpr ImVec4 GREEN       = {0.133f, 0.773f, 0.369f, 1.f};  // #22C55E
constexpr ImVec4 RED         = {0.937f, 0.267f, 0.267f, 1.f};  // #EF4444
constexpr ImVec4 ORANGE      = {0.976f, 0.627f, 0.118f, 1.f};  // #F9A01E
constexpr ImVec4 PURPLE      = {0.671f, 0.392f, 0.965f, 1.f};  // #AB63F6
constexpr ImVec4 CYAN        = {0.098f, 0.780f, 0.878f, 1.f};  // #19C7E0
constexpr ImVec4 PINK        = {0.941f, 0.267f, 0.600f, 1.f};  // #F04499
constexpr ImVec4 YELLOW      = {0.973f, 0.878f, 0.145f, 1.f};  // #F8E025

// Process colours (for Gantt chart etc.)
static const ImVec4 PROC_COLORS[] = {
    {0.937f, 0.267f, 0.267f, 1.f},  // red
    {0.133f, 0.773f, 0.369f, 1.f},  // green
    {0.231f, 0.510f, 0.965f, 1.f},  // blue
    {0.671f, 0.392f, 0.965f, 1.f},  // purple
    {0.976f, 0.627f, 0.118f, 1.f},  // orange
    {0.941f, 0.267f, 0.600f, 1.f},  // pink
    {0.098f, 0.780f, 0.878f, 1.f},  // cyan
    {0.973f, 0.878f, 0.145f, 1.f},  // yellow
};
constexpr int PROC_COLOR_COUNT = 8;

inline ImVec4 procColor(int pid) {
    return PROC_COLORS[pid % PROC_COLOR_COUNT];
}

// ── Apply style ───────────────────────────────────────────────────────────────
inline void Apply() {
    ImGuiStyle& s = ImGui::GetStyle();
    ImVec4* c = s.Colors;

    s.WindowRounding    = 8.f;
    s.ChildRounding     = 6.f;
    s.FrameRounding     = 5.f;
    s.PopupRounding     = 6.f;
    s.ScrollbarRounding = 4.f;
    s.GrabRounding      = 4.f;
    s.TabRounding       = 6.f;
    s.FramePadding      = {8.f, 5.f};
    s.ItemSpacing       = {8.f, 6.f};
    s.WindowPadding     = {14.f, 14.f};
    s.ScrollbarSize     = 10.f;
    s.GrabMinSize       = 8.f;
    s.WindowBorderSize  = 1.f;
    s.FrameBorderSize   = 1.f;
    s.TabBorderSize     = 0.f;
    s.IndentSpacing     = 14.f;

    c[ImGuiCol_WindowBg]             = BG;
    c[ImGuiCol_ChildBg]              = CARD;
    c[ImGuiCol_PopupBg]              = CARD;
    c[ImGuiCol_Border]               = BORDER;
    c[ImGuiCol_BorderShadow]         = {0,0,0,0};

    c[ImGuiCol_FrameBg]              = CARD2;
    c[ImGuiCol_FrameBgHovered]       = {CARD2.x+.04f, CARD2.y+.04f, CARD2.z+.04f, 1.f};
    c[ImGuiCol_FrameBgActive]        = {CARD2.x+.08f, CARD2.y+.08f, CARD2.z+.08f, 1.f};

    c[ImGuiCol_TitleBg]              = SIDEBAR;
    c[ImGuiCol_TitleBgActive]        = SIDEBAR;
    c[ImGuiCol_TitleBgCollapsed]     = SIDEBAR;

    c[ImGuiCol_MenuBarBg]            = SIDEBAR;
    c[ImGuiCol_ScrollbarBg]          = {0,0,0,0};
    c[ImGuiCol_ScrollbarGrab]        = BORDER;
    c[ImGuiCol_ScrollbarGrabHovered] = {BORDER.x+.05f,BORDER.y+.05f,BORDER.z+.05f,1.f};
    c[ImGuiCol_ScrollbarGrabActive]  = BLUE;

    c[ImGuiCol_CheckMark]            = BLUE;
    c[ImGuiCol_SliderGrab]           = BLUE;
    c[ImGuiCol_SliderGrabActive]     = BLUE_HOVER;

    c[ImGuiCol_Button]               = CARD2;
    c[ImGuiCol_ButtonHovered]        = BLUE_DIM;
    c[ImGuiCol_ButtonActive]         = BLUE;

    c[ImGuiCol_Header]               = BLUE_DIM;
    c[ImGuiCol_HeaderHovered]        = {BLUE.x,BLUE.y,BLUE.z,0.35f};
    c[ImGuiCol_HeaderActive]         = BLUE;

    c[ImGuiCol_Separator]            = BORDER;
    c[ImGuiCol_SeparatorHovered]     = BLUE;
    c[ImGuiCol_SeparatorActive]      = BLUE;

    c[ImGuiCol_ResizeGrip]           = {0,0,0,0};
    c[ImGuiCol_ResizeGripHovered]    = BORDER;
    c[ImGuiCol_ResizeGripActive]     = BLUE;

    c[ImGuiCol_Tab]                  = CARD2;
    c[ImGuiCol_TabHovered]           = {BLUE.x,BLUE.y,BLUE.z,0.35f};
    c[ImGuiCol_TabActive]            = BLUE;
    c[ImGuiCol_TabUnfocused]         = CARD2;
    c[ImGuiCol_TabUnfocusedActive]   = CARD;

    c[ImGuiCol_PlotLines]            = BLUE;
    c[ImGuiCol_PlotLinesHovered]     = CYAN;
    c[ImGuiCol_PlotHistogram]        = BLUE;
    c[ImGuiCol_PlotHistogramHovered] = CYAN;

    c[ImGuiCol_TableHeaderBg]        = CARD2;
    c[ImGuiCol_TableBorderStrong]    = BORDER;
    c[ImGuiCol_TableBorderLight]     = {BORDER.x,BORDER.y,BORDER.z,0.4f};
    c[ImGuiCol_TableRowBg]           = {0,0,0,0};
    c[ImGuiCol_TableRowBgAlt]        = {1,1,1,0.03f};

    c[ImGuiCol_TextSelectedBg]       = {BLUE.x,BLUE.y,BLUE.z,0.35f};
    c[ImGuiCol_DragDropTarget]       = BLUE;
    c[ImGuiCol_NavHighlight]         = BLUE;
    c[ImGuiCol_NavWindowingHighlight]= {1,1,1,0.7f};
    c[ImGuiCol_NavWindowingDimBg]    = {0.8f,0.8f,0.8f,0.2f};
    c[ImGuiCol_ModalWindowDimBg]     = {0,0,0,0.4f};

    c[ImGuiCol_Text]                 = TEXT;
    c[ImGuiCol_TextDisabled]         = TEXT_DIM;
}

} // namespace Theme
// ui_menu.h - full menu layout with placeholder navigation and demo state.
//
// Integration:
//   1. ImGui::CreateContext() and your platform/renderer backends, as usual.
//   2. Optional, before the first frame:
//        ui::LoadFonts("Inter-Regular.ttf", "Inter-Medium.ttf", "Inter-SemiBold.ttf");
//   3. Keep one ui::Menu alive and call menu.Render() between ImGui::NewFrame() and ImGui::Render().
#pragma once

#include <vector>

#include "imgui.h"
#include "ui_widgets.h"

namespace ui {

// TODO: Wire your config here - replace these placeholders with your own settings struct.
struct DemoConfig {
    struct SectionA {
        bool     enabled = true;
        bool     toggle1 = false, toggle2 = false, toggle3 = false;
        int      slider = 18;
        int      combo = 0;
        bool     popupToggle = true;
        int      popupSlider = 40;
    } a;
    struct SectionB {
        bool     enabled = true;
        bool     toggle1 = false, toggle2 = false, toggle3 = false;
        int      combo = 0;
        int      slider = 100;
        bool     popupToggle = false;
        float    popupSlider = 1.0f;
    } b;
    struct SectionC {
        bool     enabled = true;
        int      mode = 0;
        ImGuiKey key1 = ImGuiKey_None;
        bool     toggle[7] = {};
        int      strength = 50;
        int      detail = 0;
        ImGuiKey key2 = ImGuiKey_None;
        int      duration = 250;
        int      popupCombo = 0;
    } c;
    struct Global {
        bool     toggle = true;
        int      combo = 0;
        int      slider = 50;
    } global;
};

struct Tab {
    const char* label;
    IconRef     icon;
    void (*draw)(DemoConfig& config, float fillHeight);   // draws the two-column card grid
};

struct Page {
    const char*      label;
    IconRef          icon;
    std::vector<Tab> tabs;
    int              activeTab = 0;
};

struct Category {
    const char*       label;
    IconRef           icon;
    std::vector<Page> pages;
};

struct Profile {
    const char* name = "Username";
    const char* status = "Status: Placeholder";
    void (*onAction)() = nullptr;   // round arrow button
};

class Menu {
public:
    Menu();                               // fills the placeholder navigation
    void Render();

    DemoConfig            config;
    Profile               profile;
    std::vector<Category> categories;

    // Replace to draw your own logo (e.g. drawList->AddImage) inside [min, max].
    void (*drawLogo)(ImDrawList* drawList, ImVec2 min, ImVec2 max);

private:
    void DrawSidebar(ImVec2 origin);
    void DrawTopBar(ImVec2 origin);
    void DrawContent(ImVec2 origin);
    Page* ActivePage();

    int   category_ = 0;                  // selected page
    int   page_ = 0;
    int   openCategory_ = 0;              // expanded accordion group, -1 = none
    int   shownKey_ = -1;                 // page + tab, drives the transition
    float transition_ = 1.0f;
};

} // namespace ui

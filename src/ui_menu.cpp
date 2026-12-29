// ui_menu.cpp - layout: sidebar, top pills, two-column card grid, placeholder pages.
#include "ui_menu.h"

#include "imgui_internal.h"
#include "ui_anim.h"
#include "ui_glass.h"

namespace ui {
namespace {

// ================================================================ Placeholder pages
const char* const kModes[]      = {"Default", "Option B", "Option C"};
const char* const kPriorities[] = {"Automatic", "Manual", "Custom"};
const char* const kPolicies[]   = {"Balanced", "Fast", "Precise"};
const char* const kDetails[]    = {"Minimal", "Standard", "Full"};

// Mirrors the reference layout: two cards on the left, one tall card on the right.
void DrawPrimaryTab(DemoConfig& cfg, float fillHeight)
{
    // TODO: Wire your config here - swap each &cfg.* pointer and label for your real option.
    BeginColumns(fillHeight);

    BeginCard("Section Title##a", "Choose what this section controls", &cfg.a.enabled);
    ToggleRow("Toggle Option##1", &cfg.a.toggle1, "settings_a");
    if (BeginSettingsPopup("settings_a")) {
        ToggleRow("Sub Toggle", &cfg.a.popupToggle);
        SliderIntRow("Sub Slider", &cfg.a.popupSlider, 0, 100, 1, "%d%%");
        EndSettingsPopup();
    }
    ToggleRow("Toggle Option##2", &cfg.a.toggle2);
    ToggleRow("Toggle Option##3", &cfg.a.toggle3);
    SliderIntRow("Slider Option", &cfg.a.slider, 0, 140, 1);
    ComboRow("Dropdown Option", &cfg.a.combo, kPriorities, IM_ARRAYSIZE(kPriorities));
    EndCard();

    BeginCard("Section Title##b", "Short description of this section", &cfg.b.enabled, true);
    ToggleRow("Toggle Option##1", &cfg.b.toggle1, "settings_b");
    if (BeginSettingsPopup("settings_b")) {
        ToggleRow("Sub Toggle", &cfg.b.popupToggle);
        SliderFloatRow("Sub Slider", &cfg.b.popupSlider, 0.0f, 5.0f, 0.1f, "%.1f x");
        EndSettingsPopup();
    }
    ToggleRow("Toggle Option##2", &cfg.b.toggle2);
    ToggleRow("Toggle Option##3", &cfg.b.toggle3);
    ComboRow("Dropdown Option", &cfg.b.combo, kPolicies, IM_ARRAYSIZE(kPolicies));
    SliderIntRow("Slider Option", &cfg.b.slider, 0, 750, 5);
    EndCard();

    NextColumn();

    BeginCard("Section Title##c", "Short description of this section", &cfg.c.enabled, true);
    ComboRow("Dropdown Option##mode", &cfg.c.mode, kModes, IM_ARRAYSIZE(kModes));
    KeybindRow("Keybind Option##1", &cfg.c.key1);
    ToggleRow("Toggle Option##0", &cfg.c.toggle[0], "settings_c");
    if (BeginSettingsPopup("settings_c")) {
        ComboRow("Sub Dropdown", &cfg.c.popupCombo, kModes, IM_ARRAYSIZE(kModes));
        EndSettingsPopup();
    }
    ToggleRow("Toggle Option##1", &cfg.c.toggle[1]);
    ToggleRow("Toggle Option##2", &cfg.c.toggle[2]);
    ToggleRow("Toggle Option##3", &cfg.c.toggle[3]);
    ToggleRow("Toggle Option##4", &cfg.c.toggle[4]);
    SliderIntRow("Slider Option##strength", &cfg.c.strength, 0, 100, 1, "%d%%");
    ComboRow("Dropdown Option##detail", &cfg.c.detail, kDetails, IM_ARRAYSIZE(kDetails));
    ToggleRow("Toggle Option##5", &cfg.c.toggle[5]);
    KeybindRow("Keybind Option##2", &cfg.c.key2);
    SliderIntRow("Slider Option##duration", &cfg.c.duration, 0, 1300, 10, "%d ms");
    EndCard();

    EndColumns();
}

// Template for further tabs: copy it, rename it, and point a Tab entry at your copy.
void DrawGenericTab(DemoConfig& cfg, float fillHeight)
{
    // TODO: Wire your config here
    BeginColumns(fillHeight);
    BeginCard("Section Title##left", "Short description of this section", &cfg.global.toggle);
    ToggleRow("Toggle Option", &cfg.global.toggle);
    ComboRow("Dropdown Option", &cfg.global.combo, kModes, IM_ARRAYSIZE(kModes));
    EndCard();
    NextColumn();
    BeginCard("Section Title##right", "Short description of this section");
    SliderIntRow("Slider Option", &cfg.global.slider, 0, 100, 1, "%d%%");
    EndCard();
    EndColumns();
}

// Placeholder mark: a six-spoke asterisk and a two-line wordmark.
void DrawPlaceholderLogo(ImDrawList* dl, ImVec2 min, ImVec2 max)
{
    const Theme& theme = GetTheme();
    const ImU32 white = ImGui::GetColorU32(theme.color.text);
    const ImU32 muted = ImGui::GetColorU32(theme.color.textMuted);
    const float cy = (min.y + max.y) * 0.5f;
    const ImVec2 mark(min.x + S(42.0f), cy - S(8.0f));
    for (int i = 0; i < 3; ++i) {
        const float angle = IM_PI * static_cast<float>(i) / 3.0f + IM_PI / 6.0f;
        const ImVec2 arm(ImCos(angle) * S(14.0f), ImSin(angle) * S(14.0f));
        dl->AddLine(ImVec2(mark.x - arm.x, mark.y - arm.y), ImVec2(mark.x + arm.x, mark.y + arm.y), white, S(5.0f));
    }
    ImFont* font = theme.text.title.font != nullptr ? theme.text.title.font : ImGui::GetFont();
    dl->AddText(font, S(34.0f), ImVec2(min.x + S(64.0f), cy - S(27.0f)), white, "LOGO");
    dl->AddText(font, S(15.0f), ImVec2(min.x + S(92.0f), cy + S(4.0f)), muted, "placeholder");
}

} // namespace

Menu::Menu() : drawLogo(DrawPlaceholderLogo)
{
    // TODO: Wire your config here - rename categories, pages and tabs; assign a draw function per tab.
    const std::vector<Tab> tabs = {
        {"Tab One", {Icon::Radar}, DrawPrimaryTab},
        {"Tab Two", {Icon::Pointer}, DrawGenericTab},
        {"Tab Three", {Icon::Funnel}, DrawGenericTab},
    };
    categories = {
        {"Category 1", {Icon::Target},
         {{"Sub Page 1", {Icon::Target}, tabs}, {"Sub Page 2", {Icon::Pointer}, tabs},
          {"Sub Page 3", {Icon::Radar}, tabs}}},
        {"Category 2", {Icon::Monitor}, {{"Sub Page 1", {Icon::Monitor}, tabs}, {"Sub Page 2", {Icon::User}, tabs}}},
        {"Category 3", {Icon::Hexagon}, {{"Sub Page 1", {Icon::Hexagon}, tabs}, {"Sub Page 2", {Icon::Funnel}, tabs}}},
        {"Category 4", {Icon::Shield}, {{"Sub Page 1", {Icon::Shield}, tabs}}},
    };
}

Page* Menu::ActivePage()
{
    if (category_ < 0 || category_ >= static_cast<int>(categories.size()))
        return nullptr;
    std::vector<Page>& pages = categories[static_cast<size_t>(category_)].pages;
    if (page_ < 0 || page_ >= static_cast<int>(pages.size()))
        return nullptr;
    return &pages[static_cast<size_t>(page_)];
}

void Menu::Render()
{
    const Theme& theme = GetTheme();
    const Metrics& m = theme.metric;
    const ImVec2 size(S(m.window.x), S(m.window.y));

    ImGui::SetNextWindowSize(size, ImGuiCond_Always);
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_FirstUseEver, ImVec2(0.5f, 0.5f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, S(m.windowRounding));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, S(m.scrollbar));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab, theme.color.scrollGrab);

    if (ImGui::Begin("##ui_menu", nullptr,
                     ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground
                     | ImGuiWindowFlags_NoScrollWithMouse)) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 origin = ImGui::GetWindowPos();
        const ImVec2 end(origin.x + size.x, origin.y + size.y);
        const float divider = origin.x + S(m.sidebarWidth);
        const float logoBottom = origin.y + S(m.logoHeight);

        DrawGlassWindow(dl, origin, end, S(m.windowRounding));
        const ImU32 line = ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, theme.material.divider));
        dl->AddLine(ImVec2(divider, origin.y + S(m.border)), ImVec2(divider, end.y - S(m.border)), line, S(m.border));
        dl->AddLine(ImVec2(origin.x + S(m.border), logoBottom), ImVec2(divider, logoBottom), line, S(m.border));

        DrawSidebar(origin);
        DrawTopBar(origin);
        DrawContent(origin);
    }
    ImGui::End();
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(5);
}

void Menu::DrawSidebar(ImVec2 origin)
{
    const Metrics& m = GetTheme().metric;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float cardWidth = S(m.sidebarWidth - m.sidePad * 2.0f);
    const float profileTop = origin.y + S(m.window.y - m.profileBottomPad - m.profileHeight);

    if (drawLogo != nullptr)
        drawLogo(dl, origin, ImVec2(origin.x + S(m.sidebarWidth), origin.y + S(m.logoHeight)));

    // Scrolls with the mouse wheel if you add more categories than fit.
    const float navTop = origin.y + S(m.logoHeight + m.border);
    ImGui::SetCursorScreenPos(ImVec2(origin.x + S(m.border), navTop));
    ImGui::BeginChild("##nav", ImVec2(S(m.sidebarWidth - 2.0f * m.border), profileTop - navTop - S(m.navGroupGap)),
                      0, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoBackground);
    ImGui::Dummy(ImVec2(0.0f, S(m.navTopPad)));
    ImGui::Indent(S(m.sidePad - m.border));

    for (int c = 0; c < static_cast<int>(categories.size()); ++c) {
        Category& category = categories[static_cast<size_t>(c)];
        ImGui::PushID(c);
        const bool toggled = BeginNavGroup(category.label, category.icon, openCategory_ == c, cardWidth);
        for (int p = 0; p < static_cast<int>(category.pages.size()); ++p) {
            const Page& page = category.pages[static_cast<size_t>(p)];
            ImGui::PushID(p);
            if (NavItem(page.label, page.icon, category_ == c && page_ == p) && openCategory_ == c) {
                category_ = c;
                page_ = p;
            }
            ImGui::PopID();
        }
        EndNavGroup();
        ImGui::PopID();
        if (toggled)
            openCategory_ = openCategory_ == c ? -1 : c;
    }
    ImGui::Unindent(S(m.sidePad - m.border));
    ImGui::EndChild();

    if (ProfileCard(profile.name, profile.status, ImVec2(origin.x + S(m.sidePad), profileTop),
                    cardWidth) && profile.onAction != nullptr)
        profile.onAction();
}

void Menu::DrawTopBar(ImVec2 origin)
{
    const Metrics& m = GetTheme().metric;
    Page* page = ActivePage();

    if (page != nullptr) {
        float total = 0.0f;
        for (const Tab& tab : page->tabs)
            total += PillTabWidth(tab.label) + (total > 0.0f ? S(m.tabGap) : 0.0f);

        float x = ImFloor(origin.x + (S(m.sidebarWidth) + S(m.window.x) - total) * 0.5f);
        for (int i = 0; i < static_cast<int>(page->tabs.size()); ++i) {
            const Tab& tab = page->tabs[static_cast<size_t>(i)];
            if (PillTab(tab.label, tab.icon, page->activeTab == i, ImVec2(x, origin.y + S(m.tabTop))))
                page->activeTab = i;
            x += PillTabWidth(tab.label) + S(m.tabGap);
        }
    }

    SettingsButton("menu_settings", ImVec2(origin.x + S(m.window.x - m.topButtonRight), origin.y + S(m.topButtonY)),
                   S(m.topButtonRadius));
    if (BeginSettingsPopup("menu_settings")) {
        // TODO: Wire your config here - global menu settings.
        ToggleRow("Toggle Option", &config.global.toggle);
        ComboRow("Dropdown Option", &config.global.combo, kModes, IM_ARRAYSIZE(kModes));
        EndSettingsPopup();
    }
}

void Menu::DrawContent(ImVec2 origin)
{
    const Theme& theme = GetTheme();
    const Metrics& m = theme.metric;
    Page* page = ActivePage();
    if (page == nullptr || page->tabs.empty())
        return;
    page->activeTab = ImClamp(page->activeTab, 0, static_cast<int>(page->tabs.size()) - 1);

    // Restart the fade / slide whenever the page or tab changes.
    const int key = (category_ << 16) | (page_ << 8) | page->activeTab;
    const bool changed = key != shownKey_;
    if (changed) {
        transition_ = shownKey_ < 0 ? 1.0f : 0.0f;
        shownKey_ = key;
        ImGui::SetNextWindowScroll(ImVec2(0.0f, 0.0f));
    }
    transition_ = ImLerp(transition_, 1.0f, anim::Step(theme.speed.page));

    const ImVec2 min(origin.x + S(m.sidebarWidth + m.border), origin.y + S(m.contentTop));
    const ImVec2 size(S(m.window.x - m.sidebarWidth - 2.0f * m.border), S(m.window.y - m.contentTop - m.border));
    ImGui::SetCursorScreenPos(min);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(S(m.contentPadX - m.border), 0.0f));
    ImGui::BeginChild("##content", size, ImGuiChildFlags_AlwaysUseWindowPadding, ImGuiWindowFlags_NoBackground);
    ImGui::PopStyleVar();

    const float slide = (1.0f - transition_) * S(m.pageSlide);
    const float fillHeight = S(m.window.y - m.contentTop - m.contentTopPad - m.contentPadBottom);
    const ImVec2 start = ImGui::GetCursorScreenPos();
    ImGui::SetCursorScreenPos(ImVec2(start.x, start.y + S(m.contentTopPad) + slide));
    ImGui::Dummy(ImVec2(0.0f, 0.0f));

    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * transition_);
    ImGui::PushID(key);
    page->tabs[static_cast<size_t>(page->activeTab)].draw(config, fillHeight);
    ImGui::PopID();
    ImGui::PopStyleVar();

    // Bottom margin, minus the slide offset so the transition never creates a scrollbar.
    ImGui::Dummy(ImVec2(0.0f, ImMax(0.0f, S(m.contentPadBottom - m.border) - slide)));
    ImGui::EndChild();
}

} // namespace ui

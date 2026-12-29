// ui_widgets.h - custom ImDrawList widgets. No renderer or platform calls.
//
// Labels follow ImGui's "##" convention: "Toggle Option##3" shows "Toggle Option" with a unique ID.
#pragma once

#include "imgui.h"
#include "ui_theme.h"

namespace ui {

// ---------------------------------------------------------------- Icons
enum class Icon {
    Target, Pointer, Radar, Monitor, Hexagon, Shield, Funnel, User,
    ArrowUpRight, Chevron, Keyboard, Check, Minus, Plus
};

// Vector icon by default. If `glyph` is set and Typography::icon is loaded, the font glyph is used.
struct IconRef {
    Icon        shape = Icon::Target;
    const char* glyph = nullptr;
};

void DrawIcon(ImDrawList* drawList, IconRef icon, ImVec2 center, float size, ImU32 color,
              float rotation = 0.0f);

// ---------------------------------------------------------------- Cards and columns
// Two equal columns. `fillHeight` is the height that a card with fillColumn=true stretches to.
void BeginColumns(float fillHeight);
void NextColumn();
void EndColumns();

// Titled card with an optional master switch. Always pair with EndCard().
void BeginCard(const char* title, const char* subtitle, bool* master = nullptr, bool fillColumn = false);
void EndCard();

// ---------------------------------------------------------------- Rows (inside a card or popup)
// Returns true when the value changed. `settingsPopup` adds a gear button that opens that popup.
bool ToggleRow(const char* label, bool* value, const char* settingsPopup = nullptr);
bool SliderFloatRow(const char* label, float* value, float min, float max, float step,
                    const char* format = "%.0f");
bool SliderIntRow(const char* label, int* value, int min, int max, int step, const char* format = "%d");
bool ComboRow(const char* label, int* current, const char* const* items, int count);
bool KeybindRow(const char* label, ImGuiKey* key);   // Escape clears the binding

// True while a keybind widget is waiting for input: ignore your own hotkeys during that time.
bool IsCapturingKey();

// ---------------------------------------------------------------- Popups
// Place right after the ToggleRow that names the same id. Call EndSettingsPopup() only if true.
bool BeginSettingsPopup(const char* id);
void EndSettingsPopup();

// ---------------------------------------------------------------- Navigation and buttons
float PillTabWidth(const char* label);
bool  PillTab(const char* label, IconRef icon, bool active, ImVec2 position);

// Accordion group. Returns true when the header is clicked. Always pair with EndNavGroup().
bool BeginNavGroup(const char* label, IconRef icon, bool open, float width);
bool NavItem(const char* label, IconRef icon, bool active);
void EndNavGroup();

// Returns true when the round action button is clicked.
bool ProfileCard(const char* name, const char* status, ImVec2 position, float width);

// Round gear button that toggles the popup `popupId`.
void SettingsButton(const char* popupId, ImVec2 center, float radius);

} // namespace ui

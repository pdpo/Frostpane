// ui_theme.h - colours, metrics, animation speeds and font slots.
// Every visual constant lives here. Sizes are in "reference pixels" (scale 1.0 = a 1018 x 633 window);
// pass them through ui::S() so Theme::scale resizes the whole menu (0.85 gives a ~220 px sidebar).
// Requires Dear ImGui 1.91 or newer.
#pragma once

#include "imgui.h"
#include "imgui_internal.h"   // ImFileOpen

namespace ui {

constexpr ImVec4 Hex(unsigned rgb, float alpha = 1.0f)
{
    return ImVec4(static_cast<float>((rgb >> 16) & 0xFFu) / 255.0f,
                  static_cast<float>((rgb >> 8) & 0xFFu) / 255.0f,
                  static_cast<float>(rgb & 0xFFu) / 255.0f, alpha);
}

struct Colors {
    ImVec4 windowBg       = Hex(0x0D0D0F);
    ImVec4 popup          = Hex(0x1B1B1E, 0.97f);   // near opaque: text sits underneath
    ImVec4 scrollGrab     = Hex(0xFFFFFF, 0.12f);
    ImVec4 text           = Hex(0xF0F0F2);
    ImVec4 textLabel      = Hex(0xB4B4BC);
    ImVec4 textMuted      = Hex(0x85858E);
    ImVec4 textInactive   = Hex(0x94949E);
    ImVec4 accent         = Hex(0xFFFFFF);
    ImVec4 knobOff        = Hex(0xC6C6CC);
    ImVec4 knobGlyph      = Hex(0x17171A);
};

// One glass surface. All values are white opacity, 0..1.
struct Material {
    float fill;    // flat lift over what is behind
    float lit;     // extra rim light at the top-left corner
    float shade;   // extra rim light at the bottom-right corner
    float edge;    // rim opacity everywhere
};

struct Materials {   //           fill    lit    shade  edge
    Material window      {0.000f, 0.30f, 0.14f, 0.025f};
    Material card        {0.019f, 0.23f, 0.18f, 0.025f};
    Material cardHeader  {0.064f, 0.00f, 0.00f, 0.000f};
    Material control     {0.040f, 0.24f, 0.28f, 0.040f};
    Material controlOn   {0.200f, 0.24f, 0.28f, 0.040f};
    Material track       {0.065f, 0.24f, 0.28f, 0.085f};
    Material stepButton  {0.065f, 0.24f, 0.28f, 0.060f};
    Material navClosed   {0.036f, 0.11f, 0.17f, 0.020f};
    Material navGroup    {0.058f, 0.12f, 0.12f, 0.035f};
    Material navItem     {0.043f, 0.12f, 0.12f, 0.045f};
    Material pillIdle    {0.070f, 0.20f, 0.23f, 0.050f};
    Material pillActive  {0.158f, 0.27f, 0.34f, 0.125f};
    Material profile     {0.072f, 0.22f, 0.24f, 0.050f};
    Material popup       {0.000f, 0.24f, 0.20f, 0.060f};
    float    hover       = 0.030f;   // added to fill while hovered
    float    divider     = 0.070f;
};

struct Glass {
    float       opacity      = 1.0f;    // below 1 lets the scene show through (unblurred)
    bool        light        = true;    // the built-in light field; false = flat windowBg
    // Real blur: give the menu a blurred copy of what is behind it (your renderer makes it).
    ImTextureID backdrop     = ImTextureID{};
    ImVec2      backdropMin  = ImVec2(0.0f, 0.0f);   // screen area the texture covers;
    ImVec2      backdropMax  = ImVec2(0.0f, 0.0f);   // leave both zero for the main viewport
    float       backdropTint = 0.82f;                // windowBg opacity over the backdrop
};

struct Metrics {
    // Window
    ImVec2 window             = ImVec2(1018.0f, 633.0f);
    float  windowRounding     = 14.0f;
    float  sidebarWidth       = 259.0f;
    float  logoHeight         = 115.0f;
    float  border             = 1.0f;

    // Sidebar
    float sidePad             = 19.0f;
    float navTopPad           = 40.0f;
    float navGroupGap         = 8.0f;
    float navHeaderHeight     = 48.0f;
    float navGroupRounding    = 16.0f;
    float navBodyTopPad       = 9.0f;
    float navBodyBottomPad    = 17.0f;
    float navItemHeight       = 34.0f;
    float navItemGap          = 6.0f;
    float navItemInset        = 8.0f;
    float navIconX            = 29.0f;   // icon centre, from group left
    float navTextX            = 49.0f;
    float navSubIconX         = 26.0f;   // icon centre, from group left
    float navSubTextX         = 45.0f;
    float navTrailingX        = 23.0f;   // chevron / dot centre, from group right
    float navDotRadius        = 3.0f;
    float navIcon             = 16.0f;
    float navSubIcon          = 13.0f;
    float chevron             = 12.0f;

    // Profile card
    float profileHeight       = 54.0f;
    float profileBottomPad    = 19.0f;
    float profileAvatarX      = 26.0f;
    float profileAvatarRadius = 16.0f;
    float profileTextX        = 56.0f;
    float profileTextOffset   = 8.0f;    // name / subtitle distance from the centre line
    float profileButtonX      = 26.0f;   // from right
    float profileButtonRadius = 14.0f;

    // Top bar
    float tabTop              = 23.0f;
    float tabHeight           = 34.0f;
    float tabGap              = 11.0f;
    float tabIconX            = 24.0f;
    float tabTextX            = 38.0f;
    float tabRightPad         = 17.0f;
    float tabIcon             = 13.0f;
    float topButtonRight      = 32.0f;
    float topButtonY          = 36.0f;
    float topButtonRadius     = 13.0f;

    // Content grid
    float contentTop          = 70.0f;
    float contentTopPad       = 15.0f;
    float contentPadX         = 30.0f;
    float contentPadBottom    = 30.0f;
    float columnGap           = 16.0f;
    float cardGap             = 17.0f;
    float scrollbar           = 4.0f;
    float pageSlide           = 10.0f;

    // Cards and rows
    float cardRounding        = 11.0f;
    float cardPadX            = 16.0f;
    float cardHeaderHeight    = 63.0f;
    float cardTitleY          = 19.0f;
    float cardSubtitleY       = 43.0f;
    float cardBodyPadY        = 10.0f;
    float rowHeight           = 30.0f;
    float rowHoverInset       = 8.0f;
    float rowRounding         = 7.0f;

    // Toggle
    ImVec2 toggle             = ImVec2(39.0f, 22.0f);
    float  knobRadius         = 8.5f;
    float  knobHoverGrow      = 0.5f;
    float  gearRadius         = 11.0f;
    float  gearGap            = 8.0f;
    float  gearIcon           = 13.0f;

    // Slider
    float sliderHeight        = 47.0f;
    float sliderLabelY        = 11.0f;
    float sliderTrackY        = 33.0f;
    float sliderButtonX       = 8.0f;    // button centre, from the row edge
    float sliderButtonRadius  = 8.0f;
    float sliderTrackInset    = 23.0f;   // track start, from the row edge
    float sliderTrack         = 8.0f;
    float sliderThumb         = 6.0f;
    float sliderThumbHover    = 1.5f;
    float sliderHit           = 16.0f;
    float sliderGlyph         = 8.0f;

    // Combo / keybind buttons
    float fieldHeight         = 22.0f;
    float fieldRounding       = 7.0f;
    float fieldPadX           = 10.0f;
    float fieldIconWidth      = 30.0f;
    float fieldSeparatorPad   = 5.0f;
    float fieldChevron        = 10.0f;
    float fieldKeyboard       = 12.0f;

    // Popups
    float popupRounding       = 9.0f;
    float popupGap            = 5.0f;
    float popupPad            = 5.0f;
    float popupItemHeight     = 26.0f;
    float popupItemRounding   = 6.0f;
    float popupMinWidth       = 120.0f;
    float settingsWidth       = 250.0f;
    float settingsPad         = 12.0f;
    float screenMargin        = 4.0f;
};

struct Speeds {              // higher = snappier (exponential decay rate, 1/s)
    float hover     = 14.0f;
    float toggle    = 18.0f;
    float slider    = 20.0f;
    float drag      = 40.0f;
    float accordion = 14.0f;
    float tab       = 14.0f;
    float page      = 12.0f;
    float popup     = 18.0f;
    float blink     = 5.0f;  // keybind "listening" pulse, radians per second
};

struct TextStyle {
    ImFont* font = nullptr;  // nullptr = current ImGui font
    float   size = 14.0f;    // reference pixels (ImGui line height, not CSS em size)
};

struct Typography {
    TextStyle title       {nullptr, 18.0f};  // semibold
    TextStyle subtitle    {nullptr, 15.2f};  // regular
    TextStyle label       {nullptr, 17.0f};  // regular
    TextStyle value       {nullptr, 16.0f};  // medium
    TextStyle control     {nullptr, 14.5f};  // semibold
    TextStyle nav         {nullptr, 17.5f};  // semibold
    TextStyle navSub      {nullptr, 15.5f};  // medium
    TextStyle tab         {nullptr, 15.0f};  // medium
    TextStyle profileName {nullptr, 15.0f};  // semibold
    TextStyle profileSub  {nullptr, 14.5f};  // regular
    ImFont*   icon = nullptr;                // optional Lucide / FontAwesome
};

struct Theme {
    Colors     color;
    Materials  material;
    Glass      glass;
    Metrics    metric;
    Speeds     speed;
    Typography text;
    float      scale = 1.0f;
};

inline Theme& GetTheme()
{
    static Theme theme;
    return theme;
}

inline float S(float referencePixels) { return referencePixels * GetTheme().scale; }

// Loads the font slots. Call once, before the first frame (and after setting Theme::scale).
// Any face that is missing falls back to ImGui's default font. Returns false if a given path failed.
inline bool LoadFonts(const char* regularPath, const char* mediumPath, const char* semiboldPath,
                      const char* iconPath = nullptr)
{
    ImFontAtlas* atlas = ImGui::GetIO().Fonts;
    Theme& theme = GetTheme();
    Typography& type = theme.text;
    bool ok = true;

    auto load = [&](const char* path, float size, const ImWchar* ranges) -> ImFont* {
        if (path == nullptr)
            return nullptr;
        if (ImFileHandle file = ImFileOpen(path, "rb"))   // probe first: ImGui asserts on a missing file
            ImFileClose(file);
        else {
            ok = false;
            return nullptr;
        }
        return atlas->AddFontFromFileTTF(path, size * theme.scale, nullptr, ranges);
    };

    struct Slot { TextStyle* style; const char* path; };
    const Slot slots[] = {
        {&type.label, regularPath},      {&type.subtitle, regularPath},  {&type.profileSub, regularPath},
        {&type.value, mediumPath},       {&type.navSub, mediumPath},     {&type.tab, mediumPath},
        {&type.title, semiboldPath},     {&type.control, semiboldPath},  {&type.nav, semiboldPath},
        {&type.profileName, semiboldPath},
    };
#if IMGUI_VERSION_NUM >= 19200
    // Dynamic fonts: one ImFont per face, rasterised at whatever size is requested.
    ImFont* regular  = load(regularPath, type.label.size, nullptr);
    ImFont* medium   = load(mediumPath, type.value.size, nullptr);
    ImFont* semibold = load(semiboldPath, type.title.size, nullptr);
    for (const Slot& slot : slots)
        slot.style->font = slot.path == regularPath ? regular : slot.path == mediumPath ? medium : semibold;
#else
    // Static atlas: bake each size so nothing is stretched.
    for (const Slot& slot : slots)
        slot.style->font = load(slot.path, slot.style->size, nullptr);
#endif
    static const ImWchar iconRanges[] = {0xE000, 0xF8FF, 0};
    type.icon = load(iconPath, theme.metric.navIcon, iconRanges);
    return ok;
}

} // namespace ui

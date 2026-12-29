// ui_widgets.cpp - custom ImDrawList widgets.
#include "ui_widgets.h"

#include <cmath>
#include <unordered_map>

#include "imgui_internal.h"
#include "ui_anim.h"
#include "ui_glass.h"

namespace ui {
namespace {

using anim::Animate;
using anim::Channel;
using anim::Mix;

// ================================================================ Shared state
struct PopupState {
    bool    open = false;
    int     openedFrame = 0;
    int     drawnFrame = 0;
    int     depth = 0;
    ImGuiID parent = 0;
    ImRect  anchor;
    ImRect  rect;
    float   contentHeight = 0.0f;
    bool    fading = false;
};

struct CardState {
    ImDrawListSplitter splitter;
    ImVec2  min;
    float   width = 0.0f;
    bool    fill = false;
    ImGuiID id = 0;
};

struct NavState {
    ImDrawListSplitter splitter;
    ImVec2  min;
    float   width = 0.0f;
    float   openAmount = 0.0f;
    float   hover = 0.0f;
    ImGuiID id = 0;
};

struct ColumnState {
    ImVec2 origin;
    float  width = 0.0f;
    float  fillHeight = 0.0f;
    float  bottom = 0.0f;
    int    index = 0;
    int    cards = 0;
};

// Left edge and width of the rows in the current card or popup. ImGui resets the cursor X after
// every item, so rows position themselves from this instead.
struct Layout {
    float x = 0.0f;
    float width = 0.0f;
};

struct Context {
    std::unordered_map<ImGuiID, PopupState> popups;
    ImVector<ImGuiID> popupStack;
    ImVector<Layout>  layouts;
    CardState   card;
    NavState    nav;
    ColumnState columns;
    ImGuiID     listening = 0;
    int         listeningSince = 0;
    int         listeningSeen = 0;
    int         frame = 0;
    int         captureFrame = -1; // frame in which a keybind consumed input
    int         blockDepth = 0;   // widgets below this popup depth ignore input
    int         closing = 0;      // >0 while drawing a popup that is fading out
};

Context& Ctx()
{
    static Context context;
    const int now = ImGui::GetFrameCount();
    if (context.frame != now) {
        if (now < context.frame) {   // the ImGui context was recreated
            context.popups.clear();
            context.popupStack.clear();
            context.layouts.clear();
            context.listening = 0;
            context.closing = 0;
            context.captureFrame = -1;
        }
        context.frame = now;
        context.blockDepth = 0;
        for (auto& [id, popup] : context.popups) {
            if (popup.drawnFrame < now - 1 && popup.openedFrame < now - 1)
                popup.open = false;   // its owner is no longer on screen
            if (popup.open)
                context.blockDepth = ImMax(context.blockDepth, popup.depth);
        }
        if (context.listening != 0 && context.listeningSeen < now - 1)
            context.listening = 0;
    }
    return context;
}

// ================================================================ Drawing helpers
const Theme& T() { return GetTheme(); }

// The single place where a caller-supplied format string is used.
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-nonliteral"
#endif
template <typename Number>
void FormatValue(char* out, size_t capacity, const char* format, Number value)
{
    ImFormatString(out, capacity, format, value);
}
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#endif

ImU32 Color(const ImVec4& color, float alpha = 1.0f)
{
    return ImGui::GetColorU32(ImVec4(color.x, color.y, color.z, color.w * alpha));  // applies style alpha
}

ImFont* FontOf(const TextStyle& style) { return style.font != nullptr ? style.font : ImGui::GetFont(); }

ImVec2 TextSize(const TextStyle& style, const char* text)
{
    return FontOf(style)->CalcTextSizeA(S(style.size), FLT_MAX, 0.0f, text,
                                        ImGui::FindRenderedTextEnd(text));
}

// Left aligned, vertically centred on `centerY`.
void Text(ImDrawList* dl, const TextStyle& style, float x, float centerY, ImU32 color, const char* text)
{
    const ImVec2 position(ImFloor(x), ImFloor(centerY - S(style.size) * 0.5f + 0.5f));
    dl->AddText(FontOf(style), S(style.size), position, color, text, ImGui::FindRenderedTextEnd(text));
}

void Stroke(ImDrawList* dl, ImU32 color, float thickness, bool closed)
{
    const ImDrawFlags flags = closed ? ImDrawFlags_Closed : ImDrawFlags_None;
#if IMGUI_VERSION_NUM >= 19280
    dl->PathStroke(color, thickness, flags);
#else
    dl->PathStroke(color, flags, thickness);
#endif
}

Material Lifted(Material material, float hover)
{
    material.fill += T().material.hover * hover;
    return material;
}

// ================================================================ Input
struct Interaction {
    bool hovered = false;
    bool held = false;
    bool clicked = false;
};

bool InputBlocked()
{
    const Context& ctx = Ctx();
    return ctx.closing > 0 || ctx.popupStack.Size < ctx.blockDepth
           || ctx.listening != 0 || ctx.captureFrame == ImGui::GetFrameCount();   // the click is the binding
}

Interaction Interact(const char* id, const ImRect& r, bool repeat = false)
{
    Interaction result;
    if (InputBlocked())
        return result;
    const ImVec2 restore = ImGui::GetCursorScreenPos();
    ImGui::SetCursorScreenPos(r.Min);
    ImGui::PushItemFlag(ImGuiItemFlags_ButtonRepeat, repeat);
    result.clicked = ImGui::InvisibleButton(id, r.GetSize());
    ImGui::PopItemFlag();
    result.hovered = ImGui::IsItemHovered();
    result.held = ImGui::IsItemActive();
    if (result.hovered)
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    ImGui::SetCursorScreenPos(restore);
    return result;
}

float Hover(ImGuiID id, bool hovered)
{
    return Animate(id, Channel::Hover, hovered ? 1.0f : 0.0f, T().speed.hover, 0.0f);
}

// ================================================================ Layout
Layout RowLayout()
{
    const Context& ctx = Ctx();
    if (ctx.layouts.empty())
        return {ImGui::GetCursorScreenPos().x, ImGui::GetContentRegionAvail().x};
    return ctx.layouts.back();
}

// Reserves `height` (already scaled) in the current layout and returns the rectangle.
ImRect Reserve(float height)
{
    const Layout layout = RowLayout();
    const ImVec2 min(layout.x, ImGui::GetCursorScreenPos().y);
    const ImRect r(min, ImVec2(min.x + layout.width, min.y + height));
    ImGui::SetCursorScreenPos(min);
    ImGui::Dummy(r.GetSize());
    return r;
}

// Reserves a row and draws its hover highlight.
ImRect NextRow(float height, ImGuiID id)
{
    const ImRect row = Reserve(S(height));

    const float inset = S(T().metric.rowHoverInset);
    const ImRect highlight(ImVec2(row.Min.x - inset, row.Min.y), ImVec2(row.Max.x + inset, row.Max.y));
    const bool hovered = !InputBlocked() && ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem)
                         && ImGui::IsMouseHoveringRect(highlight.Min, highlight.Max);
    const float t = Hover(id ^ 0x52F1u, hovered);
    if (t > 0.0f)
        DrawGlassFill(ImGui::GetWindowDrawList(), highlight.Min, highlight.Max, S(T().metric.rowRounding),
                      T().material.hover * t);
    return row;
}

// ================================================================ Primitive controls
void DrawSwitch(ImDrawList* dl, ImGuiID id, const ImRect& r, bool on, bool hovered)
{
    const Metrics& m = T().metric;
    const Colors& c = T().color;
    const float t = Animate(id, Channel::Value, on ? 1.0f : 0.0f, T().speed.toggle);
    const float h = Hover(id, hovered);
    const float rounding = r.GetHeight() * 0.5f;

    const Materials& mat = T().material;
    DrawGlass(dl, r.Min, r.Max, rounding, Lifted(MixMaterial(mat.control, mat.controlOn, t), h));

    const ImVec2 knob(ImLerp(r.Min.x + rounding, r.Max.x - rounding, t), r.GetCenter().y);
    dl->AddCircleFilled(knob, S(m.knobRadius + m.knobHoverGrow * h), Color(Mix(c.knobOff, c.accent, t)));

    const float glyph = S(m.knobRadius);
    if (t < 1.0f)
        DrawIcon(dl, {Icon::Minus}, knob, glyph * 1.3f, Color(c.knobGlyph, 1.0f - t));
    if (t > 0.0f)
        DrawIcon(dl, {Icon::Check}, knob, glyph * 1.3f, Color(c.knobGlyph, t));
}

// Round button; returns true on click.
bool RoundButton(const char* id, ImVec2 center, float radius, Icon icon, float iconSize, bool repeat,
                 bool lit = false)
{
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const Colors& c = T().color;
    const ImRect r(ImVec2(center.x - radius, center.y - radius), ImVec2(center.x + radius, center.y + radius));
    const ImGuiID key = ImGui::GetID(id);
    const Interaction in = Interact(id, r, repeat);
    const float h = ImMax(Hover(key, in.hovered), lit ? 1.0f : 0.0f);

    DrawGlass(dl, r.Min, r.Max, radius, Lifted(T().material.stepButton, h * 2.0f));
    DrawIcon(dl, {icon}, center, iconSize * (in.held ? 0.9f : 1.0f), Color(Mix(c.textLabel, c.accent, h)));
    return in.clicked;
}

// ================================================================ Popup layer
void OpenPopup(ImGuiID id)
{
    PopupState& popup = Ctx().popups[id];
    popup.open = !popup.open;
    popup.openedFrame = ImGui::GetFrameCount();
}

bool IsInsidePopupTree(ImGuiID id, ImVec2 point)
{
    const Context& ctx = Ctx();
    for (const auto& [childId, popup] : ctx.popups) {
        if (childId == id && popup.rect.Contains(point))
            return true;
        if (popup.parent == id && popup.open && IsInsidePopupTree(childId, point))
            return true;
    }
    return false;
}

// Animated overlay window anchored to PopupState::anchor, right edges aligned.
bool BeginPopupLayer(ImGuiID id, float width, float padding)
{
    Context& ctx = Ctx();
    const Metrics& m = T().metric;
    PopupState& popup = ctx.popups[id];
    const int now = ImGui::GetFrameCount();

    popup.drawnFrame = now;
    popup.parent = ctx.popupStack.empty() ? 0 : ctx.popupStack.back();
    popup.depth = ctx.popupStack.Size + 1;
    if (popup.parent != 0 && !ctx.popups[popup.parent].open)
        popup.open = false;

    if (popup.open && popup.openedFrame != now && ctx.listening == 0) {
        const bool clickedOutside = (ImGui::IsMouseClicked(ImGuiMouseButton_Left)
                                     || ImGui::IsMouseClicked(ImGuiMouseButton_Right))
                                    && !IsInsidePopupTree(id, ImGui::GetIO().MousePos);
        const bool escaped = popup.depth >= ctx.blockDepth && ImGui::IsKeyPressed(ImGuiKey_Escape, false);
        if (clickedOutside || escaped)
            popup.open = false;
    }

    const float t = Animate(id, Channel::Open, popup.open ? 1.0f : 0.0f, T().speed.popup, 0.0f);
    if (!popup.open && t <= 0.0f) {
        popup.rect = ImRect();
        return false;
    }

    // First frame: height unknown, so lay out invisibly and measure.
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    const bool measuring = popup.contentHeight <= 0.0f;
    const float eased = anim::EaseOut(t);
    const float fullHeight = measuring ? viewport->Size.y : popup.contentHeight;
    const float height = ImMax(1.0f, measuring ? fullHeight : fullHeight * eased);

    const float margin = S(m.screenMargin);
    float x = popup.anchor.Max.x - width;
    float y = popup.anchor.Max.y + S(m.popupGap);
    if (!measuring && y + fullHeight > viewport->Pos.y + viewport->Size.y - margin)
        y = popup.anchor.Min.y - S(m.popupGap) - height;   // flip above the anchor
    x = ImClamp(x, viewport->Pos.x + margin,
                ImMax(viewport->Pos.x + margin, viewport->Pos.x + viewport->Size.x - width - margin));

    ImGui::SetNextWindowPos(ImVec2(ImFloor(x), ImFloor(y)));
    ImGui::SetNextWindowSize(ImVec2(width, height));
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * (measuring ? 0.0f : eased));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(1.0f, 1.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));

    char name[32];
    ImFormatString(name, IM_ARRAYSIZE(name), "##ui_popup_%08X", id);
    ImGui::Begin(name, nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings
                 | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow());

    const ImVec2 min = ImGui::GetWindowPos();
    popup.rect = ImRect(min, ImVec2(min.x + width, min.y + height));
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(popup.rect.Min, popup.rect.Max, Color(T().color.popup), S(m.popupRounding));
    DrawGlassRim(dl, popup.rect.Min, popup.rect.Max, S(m.popupRounding), T().material.popup);

    ctx.popupStack.push_back(id);
    ctx.layouts.push_back({min.x + padding, width - padding * 2.0f});
    popup.fading = !popup.open;   // fixed for this frame: a click inside may change `open`
    if (popup.fading)
        ++ctx.closing;
    ImGui::SetCursorScreenPos(ImVec2(min.x + padding, min.y + padding));
    ImGui::Dummy(ImVec2(0.0f, 0.0f));
    return true;
}

void EndPopupLayer(float padding)
{
    Context& ctx = Ctx();
    const ImGuiID id = ctx.popupStack.back();
    PopupState& popup = ctx.popups[id];
    popup.contentHeight = ImGui::GetCursorScreenPos().y - ImGui::GetWindowPos().y + padding;
    if (popup.fading)
        --ctx.closing;
    ctx.popupStack.pop_back();
    ctx.layouts.pop_back();
    ImGui::End();
    ImGui::PopStyleVar(5);
}

// ================================================================ Field button (combo / keybind)
struct Field {
    ImRect      rect;
    Interaction input;
};

// Compact right-aligned button: text | separator | icon.
Field FieldButton(const ImRect& row, const char* text, Icon icon, float iconSize, float activeAmount)
{
    const Metrics& m = T().metric;
    const Colors& c = T().color;
    ImDrawList* dl = ImGui::GetWindowDrawList();

    const float textWidth = TextSize(T().text.control, text).x;
    const float width = ImFloor(S(m.fieldPadX) * 2.0f + textWidth + S(m.fieldIconWidth));
    const float top = ImFloor(row.GetCenter().y - S(m.fieldHeight) * 0.5f);

    Field field;
    field.rect = ImRect(ImVec2(row.Max.x - width, top), ImVec2(row.Max.x, top + S(m.fieldHeight)));
    field.input = Interact("##field", field.rect);
    const float h = ImMax(Hover(ImGui::GetID("##field"), field.input.hovered), activeAmount);

    Material material = Lifted(T().material.control, h);
    material.edge += 0.20f * activeAmount;   // open or listening: the whole rim lights up
    DrawGlass(dl, field.rect.Min, field.rect.Max, S(m.fieldRounding), material);
    const float cy = field.rect.GetCenter().y;
    Text(dl, T().text.control, field.rect.Min.x + S(m.fieldPadX), cy, Color(c.text), text);
    const float separator = field.rect.Max.x - S(m.fieldIconWidth);
    dl->AddLine(ImVec2(separator, field.rect.Min.y + S(m.fieldSeparatorPad)),
                ImVec2(separator, field.rect.Max.y - S(m.fieldSeparatorPad)), Color(c.accent, T().material.divider * 1.6f), S(m.border));
    DrawIcon(dl, {icon}, ImVec2(field.rect.Max.x - S(m.fieldIconWidth) * 0.5f, cy), S(iconSize),
             Color(Mix(c.textInactive, c.accent, h)), icon == Icon::Chevron ? IM_PI * 0.5f : 0.0f);
    return field;
}

void RowLabel(const ImRect& row, const char* label, float centerY)
{
    Text(ImGui::GetWindowDrawList(), T().text.label, row.Min.x, centerY, Color(T().color.textLabel), label);
}

} // namespace

// ================================================================ Icons (drawn on a 16 x 16 grid)
void DrawIcon(ImDrawList* dl, IconRef icon, ImVec2 center, float size, ImU32 color, float rotation)
{
    ImFont* iconFont = T().text.icon;
    if (icon.glyph != nullptr && iconFont != nullptr) {
        const ImVec2 extent = iconFont->CalcTextSizeA(size, FLT_MAX, 0.0f, icon.glyph);
        dl->AddText(iconFont, size, ImVec2(center.x - extent.x * 0.5f, center.y - extent.y * 0.5f), color, icon.glyph);
        return;
    }

    const float unit = size / 16.0f;
    const float line = ImMax(1.0f, unit * 1.45f);
    const float cosR = std::cos(rotation);
    const float sinR = std::sin(rotation);
    auto P = [&](float x, float y) {
        return ImVec2(center.x + (x * cosR - y * sinR) * unit, center.y + (x * sinR + y * cosR) * unit);
    };
    auto Segment = [&](float x0, float y0, float x1, float y1) { dl->AddLine(P(x0, y0), P(x1, y1), color, line); };
    auto Ring = [&](float x, float y, float radius) { dl->AddCircle(P(x, y), radius * unit, color, 0, line); };
    auto Arc = [&](float radius, float from, float to) {
        dl->PathArcTo(P(0, 0), radius * unit, from, to);
        Stroke(dl, color, line, false);
    };
    auto Shape = [&](const ImVec2* points, int count, bool closed) {
        for (int i = 0; i < count; ++i)
            dl->PathLineTo(P(points[i].x, points[i].y));
        Stroke(dl, color, line, closed);
    };

    switch (icon.shape) {
    case Icon::Target:
        Ring(0, 0, 7);
        Ring(0, 0, 2.8f);
        break;
    case Icon::Pointer: {
        const ImVec2 p[] = {{-4, -6.5f}, {6, -1}, {1.5f, 0.5f}, {4.5f, 5}, {2, 6.5f}, {-0.5f, 2}, {-3.5f, 5}};
        Shape(p, IM_ARRAYSIZE(p), true);
        break;
    }
    case Icon::Radar:
        Arc(7, -IM_PI * 0.05f, IM_PI * 1.62f);
        Arc(3.4f, IM_PI * 0.02f, IM_PI * 1.55f);
        Segment(0, 0, 5.5f, -5.5f);
        break;
    case Icon::Monitor:
        dl->AddRect(P(-7.5f, -6), P(7.5f, 6), color, 2.5f * unit);
        dl->AddTriangleFilled(P(-4.5f, -3), P(0, -3), P(-4.5f, 1.5f), color);
        break;
    case Icon::Hexagon: {
        const ImVec2 p[] = {{-7.5f, 0}, {-3.8f, -6.5f}, {3.8f, -6.5f}, {7.5f, 0}, {3.8f, 6.5f}, {-3.8f, 6.5f}};
        Shape(p, IM_ARRAYSIZE(p), true);
        Ring(0, 0, 2.6f);
        break;
    }
    case Icon::Shield: {
        const ImVec2 p[] = {{0, -7.5f}, {6.5f, -5}, {6.5f, 1}, {4, 5}, {0, 7.5f}, {-4, 5}, {-6.5f, 1}, {-6.5f, -5}};
        Shape(p, IM_ARRAYSIZE(p), true);
        Segment(-3, 0, 3, 0);
        Segment(0, -3, 0, 3);
        break;
    }
    case Icon::Funnel: {
        const ImVec2 p[] = {{-6, -5}, {-2, 1.5f}, {-2, 6.5f}, {2, 5}, {2, 1.5f}, {6, -5}};
        Shape(p, IM_ARRAYSIZE(p), false);
        dl->AddEllipse(P(0, -5), ImVec2(6 * unit, 2 * unit), color, rotation, 0, line);
        break;
    }
    case Icon::User: {
        Ring(0, -3.8f, 3.4f);
        const ImVec2 p[] = {{-6.5f, 7}, {-6.5f, 5}, {-4, 2.5f}, {4, 2.5f}, {6.5f, 5}, {6.5f, 7}};
        Shape(p, IM_ARRAYSIZE(p), false);
        break;
    }
    case Icon::ArrowUpRight: {
        Segment(-4.5f, 4.5f, 4.5f, -4.5f);
        const ImVec2 p[] = {{-2.5f, -4.5f}, {4.5f, -4.5f}, {4.5f, 2.5f}};
        Shape(p, IM_ARRAYSIZE(p), false);
        break;
    }
    case Icon::Chevron: {   // points right at rotation 0
        const ImVec2 p[] = {{-3, -6}, {3, 0}, {-3, 6}};
        Shape(p, IM_ARRAYSIZE(p), false);
        break;
    }
    case Icon::Keyboard:
        dl->AddRect(P(-8, -5.5f), P(8, 5.5f), color, 2.0f * unit);
        for (int i = -1; i <= 1; ++i)
            dl->AddCircleFilled(P(static_cast<float>(i) * 4.0f, -1.8f), line * 0.6f, color);
        Segment(-4, 2.2f, 4, 2.2f);
        break;
    case Icon::Check: {
        const ImVec2 p[] = {{-4.8f, 0.3f}, {-1.4f, 3.6f}, {5, -3.4f}};
        dl->PathLineTo(P(p[0].x, p[0].y));
        dl->PathLineTo(P(p[1].x, p[1].y));
        dl->PathLineTo(P(p[2].x, p[2].y));
        Stroke(dl, color, unit * 2.4f, false);
        break;
    }
    case Icon::Minus:
        dl->AddLine(P(-5, 0), P(5, 0), color, unit * 2.4f);
        break;
    case Icon::Plus:
        Segment(-5.5f, 0, 5.5f, 0);
        Segment(0, -5.5f, 0, 5.5f);
        break;
    }
}

// ================================================================ Columns and cards
void BeginColumns(float fillHeight)
{
    ColumnState& col = Ctx().columns;
    col = ColumnState();
    col.origin = ImGui::GetCursorScreenPos();
    col.width = ImFloor((ImGui::GetContentRegionAvail().x - S(T().metric.columnGap)) * 0.5f);
    col.fillHeight = fillHeight;
    col.bottom = col.origin.y;
}

void NextColumn()
{
    ColumnState& col = Ctx().columns;
    ++col.index;
    col.cards = 0;
    ImGui::SetCursorScreenPos(ImVec2(col.origin.x + static_cast<float>(col.index) * (col.width + S(T().metric.columnGap)),
                                     col.origin.y));
    ImGui::Dummy(ImVec2(0.0f, 0.0f));
}

void EndColumns()
{
    ColumnState& col = Ctx().columns;
    ImGui::SetCursorScreenPos(ImVec2(col.origin.x, col.bottom));
    ImGui::Dummy(ImVec2(0.0f, 0.0f));
    col = ColumnState();   // cards outside columns use the full width again
}

void BeginCard(const char* title, const char* subtitle, bool* master, bool fillColumn)
{
    Context& ctx = Ctx();
    const Metrics& m = T().metric;
    const Colors& c = T().color;
    ColumnState& col = ctx.columns;
    ImDrawList* dl = ImGui::GetWindowDrawList();

    ImGui::PushID(title);
    ImVec2 min = ImGui::GetCursorScreenPos();
    if (col.width > 0.0f)
        min.x = col.origin.x + static_cast<float>(col.index) * (col.width + S(m.columnGap));
    if (col.cards++ > 0)
        min.y += S(m.cardGap);

    CardState& card = ctx.card;
    card.min = min;
    card.width = col.width > 0.0f ? col.width : ImGui::GetContentRegionAvail().x;
    card.fill = fillColumn;
    card.id = ImGui::GetID("##card");
    card.splitter.Split(dl, 2);
    card.splitter.SetCurrentChannel(dl, 1);

    Text(dl, T().text.title, min.x + S(m.cardPadX), min.y + S(m.cardTitleY), Color(c.text), title);
    Text(dl, T().text.subtitle, min.x + S(m.cardPadX), min.y + S(m.cardSubtitleY), Color(c.textMuted), subtitle);

    if (master != nullptr) {
        const ImVec2 size(S(m.toggle.x), S(m.toggle.y));
        const ImVec2 at(min.x + card.width - S(m.cardPadX) - size.x,
                        ImFloor(min.y + (S(m.cardHeaderHeight) - size.y) * 0.5f));
        const ImRect r(at, ImVec2(at.x + size.x, at.y + size.y));
        const Interaction in = Interact("##master", r);
        if (in.clicked)
            *master = !*master;
        DrawSwitch(dl, ImGui::GetID("##master"), r, *master, in.hovered);
    }

    ImGui::SetCursorScreenPos(ImVec2(min.x + S(m.cardPadX), min.y + S(m.cardHeaderHeight + m.cardBodyPadY)));
    ImGui::Dummy(ImVec2(0.0f, 0.0f));
    ctx.layouts.push_back({min.x + S(m.cardPadX), card.width - S(m.cardPadX) * 2.0f});
}

void EndCard()
{
    Context& ctx = Ctx();
    CardState& card = ctx.card;
    ColumnState& col = ctx.columns;
    const Metrics& m = T().metric;
    const Colors& c = T().color;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ctx.layouts.pop_back();

    float bottom = ImGui::GetCursorScreenPos().y + S(m.cardBodyPadY);
    if (card.fill && col.fillHeight > 0.0f)
        bottom = ImMax(bottom, col.origin.y + col.fillHeight);
    const ImRect r(card.min, ImVec2(card.min.x + card.width, bottom));
    const float headerBottom = card.min.y + S(m.cardHeaderHeight);
    const bool hovered = !InputBlocked() && ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem)
                         && ImGui::IsMouseHoveringRect(r.Min, r.Max);
    const float h = Hover(card.id, hovered);

    card.splitter.SetCurrentChannel(dl, 0);
    const Materials& mat = T().material;
    const float rounding = S(m.cardRounding);
    DrawGlassFill(dl, r.Min, r.Max, rounding, mat.card.fill + mat.hover * 0.3f * h);
    DrawGlassFill(dl, r.Min, ImVec2(r.Max.x, headerBottom), rounding,
                  mat.cardHeader.fill - mat.card.fill, ImDrawFlags_RoundCornersTop);
    dl->AddLine(ImVec2(r.Min.x, headerBottom), ImVec2(r.Max.x, headerBottom), Color(c.accent, mat.divider * 0.5f),
                S(m.border));
    DrawGlassRim(dl, r.Min, r.Max, rounding, mat.card, 1.0f + 0.25f * h);
    card.splitter.Merge(dl);

    col.bottom = ImMax(col.bottom, bottom);
    ImGui::SetCursorScreenPos(ImVec2(card.min.x, bottom));
    ImGui::Dummy(ImVec2(0.0f, 0.0f));
    ImGui::PopID();
}

// ================================================================ Rows
bool ToggleRow(const char* label, bool* value, const char* settingsPopup)
{
    const Metrics& m = T().metric;
    const ImGuiID popupId = settingsPopup != nullptr ? ImGui::GetID(settingsPopup) : 0;

    ImGui::PushID(label);
    const ImRect row = NextRow(m.rowHeight, ImGui::GetID("##row"));
    const float cy = row.GetCenter().y;
    float right = row.Max.x;

    if (popupId != 0) {
        const ImVec2 center(right - S(m.gearRadius), cy);
        const ImVec2 radius(S(m.gearRadius), S(m.gearRadius));
        PopupState& popup = Ctx().popups[popupId];
        popup.anchor = ImRect(ImVec2(center.x - radius.x, center.y - radius.y),
                              ImVec2(center.x + radius.x, center.y + radius.y));
        if (RoundButton("##gear", center, radius.x, Icon::Hexagon, S(m.gearIcon), false, popup.open))
            OpenPopup(popupId);
        right -= S(m.gearRadius * 2.0f + m.gearGap);
    }

    const float top = ImFloor(cy - S(m.toggle.y) * 0.5f);
    const ImRect toggle(ImVec2(right - S(m.toggle.x), top), ImVec2(right, top + S(m.toggle.y)));
    const Interaction in = Interact("##toggle", ImRect(ImVec2(row.Min.x, row.Min.y), ImVec2(right, row.Max.y)));
    if (in.clicked)
        *value = !*value;

    RowLabel(row, label, row.GetCenter().y);
    DrawSwitch(ImGui::GetWindowDrawList(), ImGui::GetID("##toggle"), toggle, *value, in.hovered);
    ImGui::PopID();
    return in.clicked;
}

bool SliderFloatRow(const char* label, float* value, float min, float max, float step, const char* format)
{
    const Metrics& m = T().metric;
    const Colors& c = T().color;
    ImDrawList* dl = ImGui::GetWindowDrawList();

    ImGui::PushID(label);
    const ImRect row = NextRow(m.sliderHeight, ImGui::GetID("##row"));
    const float labelY = row.Min.y + S(m.sliderLabelY);
    const float trackY = row.Min.y + S(m.sliderTrackY);
    const float x0 = row.Min.x + S(m.sliderTrackInset);
    const float x1 = row.Max.x - S(m.sliderTrackInset);
    const float range = max - min;
    const float before = *value;

    if (RoundButton("##minus", ImVec2(row.Min.x + S(m.sliderButtonX), trackY), S(m.sliderButtonRadius),
                    Icon::Minus, S(m.sliderGlyph), true))
        *value -= step;
    if (RoundButton("##plus", ImVec2(row.Max.x - S(m.sliderButtonX), trackY), S(m.sliderButtonRadius),
                    Icon::Plus, S(m.sliderGlyph), true))
        *value += step;

    const ImRect hit(ImVec2(x0 - S(m.sliderThumb), trackY - S(m.sliderHit) * 0.5f),
                     ImVec2(x1 + S(m.sliderThumb), trackY + S(m.sliderHit) * 0.5f));
    const Interaction in = Interact("##track", hit);
    if (in.held && x1 > x0) {
        float dragged = ImSaturate((ImGui::GetIO().MousePos.x - x0) / (x1 - x0)) * range;
        if (step > 0.0f)
            dragged = std::round(dragged / step) * step;
        *value = min + dragged;
    }
    if (*value != before)
        *value = ImClamp(*value, min, max);

    char text[64];
    FormatValue(text, IM_ARRAYSIZE(text), format, static_cast<double>(*value));
    RowLabel(row, label, labelY);
    Text(dl, T().text.value, row.Max.x - TextSize(T().text.value, text).x, labelY, Color(c.text), text);

    const float fraction = range > 0.0f ? ImSaturate((*value - min) / range) : 0.0f;
    const ImGuiID id = ImGui::GetID("##track");
    const float shown = Animate(id, Channel::Value, fraction, in.held ? T().speed.drag : T().speed.slider);
    const float h = Hover(id, in.hovered || in.held);
    const float thumbX = ImLerp(x0, x1, shown);
    const float half = S(m.sliderTrack) * 0.5f;

    DrawGlass(dl, ImVec2(x0, trackY - half), ImVec2(x1, trackY + half), half, T().material.track);
    if (shown > 0.0f)
        dl->AddRectFilled(ImVec2(x0, trackY - half), ImVec2(ImMax(thumbX, x0 + half * 2.0f), trackY + half),
                          Color(c.accent, 0.92f), half);
    if (h > 0.0f)
        dl->AddCircleFilled(ImVec2(thumbX, trackY), S(m.sliderThumb + m.sliderThumbHover * 3.0f * h),
                            Color(c.accent, 0.10f * h));
    dl->AddCircleFilled(ImVec2(thumbX, trackY), S(m.sliderThumb + m.sliderThumbHover * h), Color(c.accent));
    ImGui::PopID();
    return *value != before;
}

bool SliderIntRow(const char* label, int* value, int min, int max, int step, const char* format)
{
    // Format the integer here, then hand the core a literal string (with '%' escaped).
    char raw[64];
    FormatValue(raw, IM_ARRAYSIZE(raw), format, *value);
    char literal[128];
    int out = 0;
    for (const char* in = raw; *in != '\0' && out < IM_ARRAYSIZE(literal) - 2; ++in) {
        literal[out++] = *in;
        if (*in == '%')
            literal[out++] = '%';
    }
    literal[out] = '\0';

    float proxy = static_cast<float>(*value);
    const bool changed = SliderFloatRow(label, &proxy, static_cast<float>(min), static_cast<float>(max),
                                        static_cast<float>(step), literal);
    if (changed)
        *value = static_cast<int>(std::lround(proxy));
    return changed;
}

bool ComboRow(const char* label, int* current, const char* const* items, int count)
{
    const Metrics& m = T().metric;
    const Colors& c = T().color;

    ImGui::PushID(label);
    const ImRect row = NextRow(m.rowHeight, ImGui::GetID("##row"));
    const ImGuiID popupId = ImGui::GetID("##list");
    const char* preview = (*current >= 0 && *current < count) ? items[*current] : "-";
    RowLabel(row, label, row.GetCenter().y);

    PopupState& popup = Ctx().popups[popupId];
    const float openAmount = popup.open ? 1.0f : 0.0f;
    const Field field = FieldButton(row, preview, Icon::Chevron, m.fieldChevron, openAmount);
    popup.anchor = field.rect;
    if (field.input.clicked)
        OpenPopup(popupId);

    float width = ImMax(S(m.popupMinWidth), field.rect.GetWidth());
    for (int i = 0; i < count; ++i)
        width = ImMax(width, TextSize(T().text.control, items[i]).x + S(m.fieldPadX * 2.0f + m.fieldIconWidth));

    bool changed = false;
    if (BeginPopupLayer(popupId, width, S(m.popupPad))) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        for (int i = 0; i < count; ++i) {
            ImGui::PushID(i);
            const ImRect item = Reserve(S(m.popupItemHeight));
            const Interaction in = Interact("##item", item);
            const float h = Hover(ImGui::GetID("##item"), in.hovered);
            const bool selected = i == *current;
            DrawGlassFill(dl, item.Min, item.Max, S(m.popupItemRounding), 0.08f * ImMax(h, selected ? 0.7f : 0.0f));
            Text(dl, T().text.control, item.Min.x + S(m.fieldPadX), item.GetCenter().y,
                 Color(Mix(c.textInactive, c.text, selected ? 1.0f : h)), items[i]);
            if (selected)
                dl->AddCircleFilled(ImVec2(item.Max.x - S(m.fieldPadX), item.GetCenter().y), S(m.navDotRadius),
                                    Color(c.accent));
            if (in.clicked) {
                changed = *current != i;
                *current = i;
                Ctx().popups[popupId].open = false;
            }
            ImGui::PopID();
        }
        EndPopupLayer(S(m.popupPad));
    }
    ImGui::PopID();
    return changed;
}

bool KeybindRow(const char* label, ImGuiKey* key)
{
    Context& ctx = Ctx();
    const Metrics& m = T().metric;
    const int now = ImGui::GetFrameCount();

    ImGui::PushID(label);
    const ImRect row = NextRow(m.rowHeight, ImGui::GetID("##row"));
    const ImGuiID id = ImGui::GetID("##bind");
    bool listening = ctx.listening == id;
    bool changed = false;

    if (listening) {
        ctx.listeningSeen = now;
        ctx.captureFrame = now;
        if (now > ctx.listeningSince) {   // skip the click that started listening
            if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
                changed = *key != ImGuiKey_None;
                *key = ImGuiKey_None;
                ctx.listening = 0;
            } else {
                for (int i = ImGuiKey_NamedKey_BEGIN; i < ImGuiKey_ReservedForModCtrl; ++i) {
                    const ImGuiKey candidate = static_cast<ImGuiKey>(i);
                    if (candidate == ImGuiKey_MouseWheelX || candidate == ImGuiKey_MouseWheelY)
                        continue;
                    if (ImGui::IsKeyPressed(candidate, false)) {
                        changed = *key != candidate;
                        *key = candidate;
                        ctx.listening = 0;
                        break;
                    }
                }
            }
        }
    }

    const char* name = listening ? "..." : (*key == ImGuiKey_None ? "None" : ImGui::GetKeyName(*key));
    const float pulse = listening
        ? 0.65f + 0.35f * std::sin(static_cast<float>(ImGui::GetTime()) * T().speed.blink) : 0.0f;
    RowLabel(row, label, row.GetCenter().y);
    const Field field = FieldButton(row, name, Icon::Keyboard, m.fieldKeyboard, pulse);
    if (field.input.clicked && !listening && !changed) {
        ctx.listening = id;
        ctx.listeningSince = now;
        ctx.listeningSeen = now;
    }
    ImGui::PopID();
    return changed;
}

bool IsCapturingKey() { return Ctx().listening != 0; }

// ================================================================ Settings popup
bool BeginSettingsPopup(const char* id)
{
    const Metrics& m = T().metric;
    return BeginPopupLayer(ImGui::GetID(id), S(m.settingsWidth), S(m.settingsPad));
}

void EndSettingsPopup() { EndPopupLayer(S(T().metric.settingsPad)); }

void SettingsButton(const char* popupId, ImVec2 center, float radius)
{
    const ImGuiID id = ImGui::GetID(popupId);
    PopupState& popup = Ctx().popups[id];
    popup.anchor = ImRect(ImVec2(center.x - radius, center.y - radius), ImVec2(center.x + radius, center.y + radius));
    ImGui::PushID(popupId);
    if (RoundButton("##open", center, radius, Icon::Hexagon, S(T().metric.gearIcon), false, popup.open))
        OpenPopup(id);
    ImGui::PopID();
}

// ================================================================ Navigation
float PillTabWidth(const char* label)
{
    const Metrics& m = T().metric;
    return ImFloor(S(m.tabTextX) + TextSize(T().text.tab, label).x + S(m.tabRightPad));
}

bool PillTab(const char* label, IconRef icon, bool active, ImVec2 position)
{
    const Metrics& m = T().metric;
    const Colors& c = T().color;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImRect r(position, ImVec2(position.x + PillTabWidth(label), position.y + S(m.tabHeight)));

    ImGui::PushID(label);
    const ImGuiID id = ImGui::GetID("##tab");
    const Interaction in = Interact("##tab", r);
    const float a = Animate(id, Channel::Active, active ? 1.0f : 0.0f, T().speed.tab);
    const float h = Hover(id, in.hovered);

    const Materials& mat = T().material;
    DrawGlass(dl, r.Min, r.Max, r.GetHeight() * 0.5f, Lifted(MixMaterial(mat.pillIdle, mat.pillActive, a), h));
    const ImU32 fg = Color(Mix(Mix(c.textInactive, c.textLabel, h), c.accent, a));
    DrawIcon(dl, icon, ImVec2(r.Min.x + S(m.tabIconX), r.GetCenter().y), S(m.tabIcon), fg);
    Text(dl, T().text.tab, r.Min.x + S(m.tabTextX), r.GetCenter().y, fg, label);
    ImGui::PopID();
    return in.clicked;
}

bool BeginNavGroup(const char* label, IconRef icon, bool open, float width)
{
    Context& ctx = Ctx();
    const Metrics& m = T().metric;
    const Colors& c = T().color;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    NavState& nav = ctx.nav;

    ImGui::PushID(label);
    nav.min = ImGui::GetCursorScreenPos();
    nav.width = width;
    nav.id = ImGui::GetID("##group");
    nav.openAmount = Animate(nav.id, Channel::Open, open ? 1.0f : 0.0f, T().speed.accordion);
    nav.splitter.Split(dl, 2);
    nav.splitter.SetCurrentChannel(dl, 1);

    const ImRect header(nav.min, ImVec2(nav.min.x + width, nav.min.y + S(m.navHeaderHeight)));
    const Interaction in = Interact("##header", header);
    nav.hover = Hover(nav.id, in.hovered);
    const float cy = header.GetCenter().y;
    const ImU32 fg = Color(Mix(c.textLabel, c.text, ImMax(nav.openAmount, nav.hover)));
    DrawIcon(dl, icon, ImVec2(header.Min.x + S(m.navIconX), cy), S(m.navIcon), fg);
    Text(dl, T().text.nav, header.Min.x + S(m.navTextX), cy, fg, label);
    DrawIcon(dl, {Icon::Chevron}, ImVec2(header.Max.x - S(m.navTrailingX), cy), S(m.chevron), fg,
             nav.openAmount * IM_PI * 0.5f);

    // Body: clipped to the animated height (measured on the previous frame).
    const float bodyHeight = ImGui::GetStateStorage()->GetFloat(nav.id) * anim::EaseOut(nav.openAmount);
    ImGui::PushClipRect(ImVec2(nav.min.x, header.Max.y), ImVec2(header.Max.x, header.Max.y + bodyHeight), true);
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * nav.openAmount);
    ImGui::SetCursorScreenPos(ImVec2(nav.min.x, header.Max.y + S(m.navBodyTopPad)));
    return in.clicked;
}

bool NavItem(const char* label, IconRef icon, bool active)
{
    const Metrics& m = T().metric;
    const Colors& c = T().color;
    const NavState& nav = Ctx().nav;
    ImDrawList* dl = ImGui::GetWindowDrawList();

    const ImVec2 min(nav.min.x, ImGui::GetCursorScreenPos().y);
    const ImRect r(ImVec2(min.x + S(m.navItemInset), min.y),
                   ImVec2(min.x + nav.width - S(m.navItemInset), min.y + S(m.navItemHeight)));
    ImGui::PushID(label);
    const ImGuiID id = ImGui::GetID("##item");
    Interaction in;
    if (nav.openAmount > 0.0f)
        in = Interact("##item", r);
    const float a = Animate(id, Channel::Active, active ? 1.0f : 0.0f, T().speed.tab);
    const float h = Hover(id, in.hovered);

    const float background = ImMax(a, h * 0.55f);
    if (background > 0.0f)
        DrawGlass(dl, r.Min, r.Max, r.GetHeight() * 0.5f, T().material.navItem, background);
    const ImU32 fg = Color(Mix(Mix(c.textInactive, c.textLabel, h), c.text, a));
    const float cy = r.GetCenter().y;
    DrawIcon(dl, icon, ImVec2(min.x + S(m.navSubIconX), cy), S(m.navSubIcon), fg);
    Text(dl, T().text.navSub, min.x + S(m.navSubTextX), cy, fg, label);
    if (a > 0.0f)
        dl->AddCircleFilled(ImVec2(min.x + nav.width - S(m.navTrailingX), cy), S(m.navDotRadius) * a,
                            Color(c.accent, a));
    ImGui::PopID();
    ImGui::SetCursorScreenPos(ImVec2(min.x, r.Max.y + S(m.navItemGap)));
    ImGui::Dummy(ImVec2(0.0f, 0.0f));
    return in.clicked;
}

void EndNavGroup()
{
    const Metrics& m = T().metric;
    NavState& nav = Ctx().nav;
    ImDrawList* dl = ImGui::GetWindowDrawList();

    const float bodyTop = nav.min.y + S(m.navHeaderHeight);
    const float fullBody = ImMax(0.0f, ImGui::GetCursorScreenPos().y - S(m.navItemGap) + S(m.navBodyBottomPad) - bodyTop);
    const float shownBody = ImGui::GetStateStorage()->GetFloat(nav.id) * anim::EaseOut(nav.openAmount);
    ImGui::GetStateStorage()->SetFloat(nav.id, fullBody);
    ImGui::PopStyleVar();
    ImGui::PopClipRect();

    const ImRect r(nav.min, ImVec2(nav.min.x + nav.width, bodyTop + shownBody));
    nav.splitter.SetCurrentChannel(dl, 0);
    const Materials& mat = T().material;
    DrawGlass(dl, r.Min, r.Max, S(m.navGroupRounding),
              Lifted(MixMaterial(mat.navClosed, mat.navGroup, nav.openAmount), nav.hover));
    nav.splitter.Merge(dl);

    // Rewind to the animated height; the Dummy keeps ImGui's content bounds valid.
    ImGui::GetCurrentWindow()->DC.CursorMaxPos.y = r.Max.y;
    ImGui::SetCursorScreenPos(ImVec2(nav.min.x, r.Max.y));
    ImGui::Dummy(ImVec2(0.0f, 0.0f));
    ImGui::SetCursorScreenPos(ImVec2(nav.min.x, r.Max.y + S(m.navGroupGap)));
    ImGui::Dummy(ImVec2(0.0f, 0.0f));
    ImGui::PopID();
}

bool ProfileCard(const char* name, const char* status, ImVec2 position, float width)
{
    const Metrics& m = T().metric;
    const Colors& c = T().color;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImRect r(position, ImVec2(position.x + width, position.y + S(m.profileHeight)));
    const float cy = r.GetCenter().y;

    ImGui::PushID("##profile");
    const bool hovered = !InputBlocked() && ImGui::IsWindowHovered() && ImGui::IsMouseHoveringRect(r.Min, r.Max);
    const float h = Hover(ImGui::GetID("##card"), hovered);
    DrawGlass(dl, r.Min, r.Max, r.GetHeight() * 0.5f, Lifted(T().material.profile, h * 0.5f));

    const ImVec2 avatar(r.Min.x + S(m.profileAvatarX), cy);
    const float avatarRadius = S(m.profileAvatarRadius);
    DrawGlass(dl, ImVec2(avatar.x - avatarRadius, avatar.y - avatarRadius),
              ImVec2(avatar.x + avatarRadius, avatar.y + avatarRadius), avatarRadius, T().material.navClosed);
    DrawIcon(dl, {Icon::User}, avatar, S(m.navIcon), Color(c.text));

    const float textRight = r.Max.x - S(m.profileButtonX + m.profileButtonRadius);
    ImGui::PushClipRect(r.Min, ImVec2(textRight, r.Max.y), true);   // long names never hit the button
    Text(dl, T().text.profileName, r.Min.x + S(m.profileTextX), cy - S(m.profileTextOffset), Color(c.text), name);
    Text(dl, T().text.profileSub, r.Min.x + S(m.profileTextX), cy + S(m.profileTextOffset), Color(c.textMuted), status);
    ImGui::PopClipRect();

    const bool clicked = RoundButton("##action", ImVec2(r.Max.x - S(m.profileButtonX), cy),
                                     S(m.profileButtonRadius), Icon::ArrowUpRight, S(m.gearIcon), false);
    ImGui::PopID();
    return clicked;
}

} // namespace ui

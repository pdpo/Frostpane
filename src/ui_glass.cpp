// ui_glass.cpp - frosted-glass rendering.
#include "ui_glass.h"

#include <cmath>
#include <initializer_list>

#include "imgui_internal.h"

namespace ui {
namespace {

// Light seen through the glass, as grey levels on a grid stretched over the whole window.
// Edit these (or swap in your own) to move the highlights around.
constexpr int kColumns = 33;
constexpr int kRows = 21;
constexpr unsigned char kLight[kRows * kColumns] = {
     12,  10,   8,   7,   6,   6,   7,  10,  14,  18,  19,  19,  17,  13,  11,  11,  11,  10,   9,   7,   7,   7,   6,   6,   6,   5,   5,   5,   5,   5,   5,   5,   5,
     12,  11,  10,   9,   8,   8,   9,  11,  14,  18,  21,  21,  21,  18,  15,  14,  12,  11,  10,  10,   9,   8,   7,   6,   6,   6,   5,   5,   5,   5,   5,   4,   3,
     13,  12,  11,  11,  10,  10,  11,  12,  15,  18,  21,  23,  24,  22,  21,  17,  14,  12,  11,   8,   6,   5,   4,   4,   4,   4,   5,   5,   4,   3,   3,   3,   3,
     13,  13,  13,  13,  13,  13,  15,  16,  18,  22,  28,  29,  30,  30,  28,  25,  20,  14,  12,   9,   8,  12,  11,  10,  10,   9,   8,   7,   6,   5,   5,   3,   3,
     13,  13,  13,  14,  15,  17,  20,  23,  27,  29,  32,  31,  28,  27,  28,  25,  22,  17,  11,   7,   9,  12,  10,   8,   6,   5,   5,   4,   3,   3,   1,   1,   4,
     13,  16,  18,  19,  22,  27,  32,  36,  38,  39,  39,  33,  29,  28,  31,  31,  29,  23,  18,  12,  12,  15,  12,  10,   9,   8,   8,   7,   6,   5,   4,   3,   3,
     14,  20,  22,  27,  33,  38,  43,  45,  44,  41,  37,  30,  23,  23,  26,  29,  29,  24,  20,  15,  14,  18,  15,  12,  10,   8,   8,   6,   5,   4,   4,   3,   3,
     19,  24,  29,  35,  41,  45,  48,  46,  43,  35,  29,  22,  16,  16,  19,  21,  24,  23,  21,  17,  17,  19,  15,  13,   9,   7,   7,   5,   4,   3,   3,   3,   3,
     24,  29,  34,  39,  43,  46,  44,  39,  35,  27,  21,  15,  10,  10,  12,  15,  18,  19,  20,  17,  16,  18,  15,  12,   9,   8,   6,   5,   4,   3,   2,   2,   3,
     30,  32,  36,  40,  42,  38,  34,  28,  23,  17,  11,   7,   5,   5,   7,   9,  11,  13,  14,  13,  15,  18,  15,  12,   9,   8,   6,   6,   5,   5,   4,   4,   6,
     35,  31,  32,  31,  29,  24,  20,  13,  14,  10,   5,   3,   2,   2,   3,   4,   5,   7,   8,   8,  13,  17,  15,  14,  13,  13,  13,  13,  13,  12,  11,  11,  13,
     30,  27,  25,  23,  19,  13,  12,  11,  13,  11,   9,   9,   7,   6,   6,   8,   9,  10,  11,  13,  15,  18,  19,  21,  22,  23,  23,  24,  24,  23,  21,  21,  22,
     24,  19,  17,  15,  14,  13,  14,  15,  16,  16,  19,  17,  14,  12,  11,  11,  11,  12,  14,  16,  21,  24,  26,  28,  30,  32,  32,  32,  31,  30,  27,  26,  26,
     17,  14,  14,  13,  13,  14,  18,  21,  22,  23,  27,  26,  23,  20,  16,  14,  14,  14,  16,  18,  22,  27,  28,  29,  30,  31,  31,  30,  28,  26,  24,  22,  21,
     11,   9,   7,   8,  10,  13,  16,  21,  26,  30,  34,  32,  31,  27,  21,  17,  14,  13,  14,  15,  18,  20,  21,  22,  22,  22,  21,  19,  18,  16,  14,  13,  14,
      8,   7,   7,   8,  11,  13,  16,  20,  24,  30,  34,  34,  35,  32,  28,  24,  18,  14,  11,   9,  11,  12,  12,  12,  11,  11,   9,   8,   8,   7,   6,   6,   7,
      6,   4,   4,   3,   4,   6,   9,  13,  18,  22,  27,  29,  33,  33,  30,  28,  23,  17,  12,   8,   8,   7,   5,   4,   3,   2,   3,   2,   2,   2,   2,   1,   4,
      5,   5,   5,   5,   5,   6,   7,   8,  12,  14,  18,  22,  25,  27,  28,  27,  24,  20,  16,  11,   9,   5,   3,   1,   1,   1,   0,   0,   0,   0,   0,   0,   3,
      5,   5,   7,   7,   7,   7,   8,   7,   7,   7,   8,  11,  14,  17,  19,  20,  19,  17,  15,  11,  10,   6,   3,   1,   1,   0,   0,   0,   0,   0,   0,   0,   3,
      4,   2,   2,   2,   2,   2,   2,   3,   4,   2,   3,   6,   8,  10,  11,  13,  14,  13,  11,   9,   9,   6,   4,   2,   1,   1,   0,   0,   0,   0,   0,   1,   3,
      4,   4,   4,   4,   4,   4,   4,   4,   3,   3,   3,   4,   6,   7,   9,   9,  11,  12,  12,  10,   8,   7,   7,   5,   4,   4,   3,   3,   3,   3,   3,   3,   2
};

ImU32 White(float opacity) { return ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, ImSaturate(opacity))); }

// Bilinear sample, u and v in 0..1.
float SampleLight(float u, float v)
{
    const float x = ImSaturate(u) * static_cast<float>(kColumns - 1);
    const float y = ImSaturate(v) * static_cast<float>(kRows - 1);
    const int ix = ImMin(static_cast<int>(x), kColumns - 2);
    const int iy = ImMin(static_cast<int>(y), kRows - 2);
    const float tx = x - static_cast<float>(ix);
    const float ty = y - static_cast<float>(iy);
    const unsigned char* row = kLight + iy * kColumns + ix;
    const float top = ImLerp(static_cast<float>(row[0]), static_cast<float>(row[1]), tx);
    const float bottom = ImLerp(static_cast<float>(row[kColumns]), static_cast<float>(row[kColumns + 1]), tx);
    return ImLerp(top, bottom, ty) / 255.0f;
}

// Gouraud-shaded mesh of the light field, shaped to the rounded window.
void DrawLightField(ImDrawList* dl, ImVec2 min, ImVec2 max, float rounding, float opacity)
{
    constexpr int kCornerSteps = 8;
    constexpr float kEdgeInset = 0.5f;   // keeps the unsmoothed mesh edge under the rim
    min = ImVec2(min.x + kEdgeInset, min.y + kEdgeInset);
    max = ImVec2(max.x - kEdgeInset, max.y - kEdgeInset);
    const float width = max.x - min.x;
    const float height = max.y - min.y;
    const float radius = ImMin(rounding, ImMin(width, height) * 0.5f);
    if (width <= 0.0f || height <= 0.0f)
        return;

    // Row positions: extra samples through both corner arcs, the light grid in between.
    float rows[kRows + 2 * (kCornerSteps + 1)];
    int rowCount = 0;
    for (int i = 0; i <= kCornerSteps; ++i)
        rows[rowCount++] = min.y + radius * (1.0f - std::cos(IM_PI * 0.5f * static_cast<float>(i) / kCornerSteps));
    for (int i = 0; i < kRows; ++i) {
        const float y = min.y + height * static_cast<float>(i) / (kRows - 1);
        if (y > min.y + radius && y < max.y - radius)
            rows[rowCount++] = y;
    }
    for (int i = kCornerSteps; i >= 0; --i)
        rows[rowCount++] = max.y - radius * (1.0f - std::cos(IM_PI * 0.5f * static_cast<float>(i) / kCornerSteps));

    const ImVec2 uv = ImGui::GetFontTexUvWhitePixel();
    dl->PrimReserve((rowCount - 1) * (kColumns - 1) * 6, rowCount * kColumns);
    const unsigned first = dl->_VtxCurrentIdx;
    for (int r = 0; r < rowCount; ++r) {
        const float y = rows[r];
        const float intoCorner = ImMax(0.0f, ImMax(min.y + radius - y, y - (max.y - radius)));
        const float inset = radius - std::sqrt(ImMax(0.0f, radius * radius - intoCorner * intoCorner));
        for (int c = 0; c < kColumns; ++c) {
            const float x = ImClamp(min.x + width * static_cast<float>(c) / (kColumns - 1),
                                    min.x + inset, max.x - inset);
            const float grey = SampleLight((x - min.x) / width, (y - min.y) / height);
            dl->PrimWriteVtx(ImVec2(x, y), uv, ImGui::GetColorU32(ImVec4(grey, grey, grey, opacity)));
        }
    }
    for (int r = 0; r < rowCount - 1; ++r)
        for (int c = 0; c < kColumns - 1; ++c) {
            const unsigned a = first + static_cast<unsigned>(r * kColumns + c);
            const unsigned b = a + static_cast<unsigned>(kColumns);
            for (const unsigned index : {a, a + 1u, b + 1u, a, b + 1u, b})
                dl->PrimWriteIdx(static_cast<ImDrawIdx>(index));
        }
}

} // namespace

Material MixMaterial(const Material& a, const Material& b, float t)
{
    t = ImSaturate(t);
    return {ImLerp(a.fill, b.fill, t), ImLerp(a.lit, b.lit, t), ImLerp(a.shade, b.shade, t),
            ImLerp(a.edge, b.edge, t)};
}

void DrawGlassFill(ImDrawList* dl, ImVec2 min, ImVec2 max, float rounding, float opacity, ImDrawFlags corners)
{
    if (opacity > 0.0f)
        dl->AddRectFilled(min, max, White(opacity), rounding, corners);
}

// Draws a white outline, then re-weights each vertex: bright at the top-left and bottom-right
// corners, faint at the other two, and half as strong on the vertical sides.
void DrawGlassRim(ImDrawList* dl, ImVec2 min, ImVec2 max, float rounding, const Material& material, float amount)
{
    const float width = max.x - min.x;
    const float height = max.y - min.y;
    if (amount <= 0.0f || width <= 0.0f || height <= 0.0f)
        return;

    const int first = dl->VtxBuffer.Size;
    dl->AddRect(min, max, White(1.0f), rounding);

    const float radius = ImMin(rounding, ImMin(width, height) * 0.5f);
    for (int i = first; i < dl->VtxBuffer.Size; ++i) {
        ImDrawVert& vertex = dl->VtxBuffer[i];
        const ImVec2 p = vertex.pos;
        // Outward normal of the nearest point on the rounded rectangle.
        float nx = p.x - ImClamp(p.x, min.x + radius, max.x - radius);
        float ny = p.y - ImClamp(p.y, min.y + radius, max.y - radius);
        const float length = std::sqrt(nx * nx + ny * ny);
        ny = length > 0.0f ? std::fabs(ny) / length : 0.0f;

        const float t = 0.5f * (ImSaturate((p.x - min.x) / width) + ImSaturate((p.y - min.y) / height));
        const float specular = material.lit * ImMax(0.0f, 1.0f - 2.0f * t)
                               + material.shade * ImMax(0.0f, 2.0f * t - 1.0f);
        const float opacity = ImSaturate((material.edge + specular * (0.5f + 0.5f * ny)) * amount);

        const float coverage = static_cast<float>((vertex.col >> IM_COL32_A_SHIFT) & 0xFFu);   // keeps anti-aliasing
        vertex.col = (vertex.col & ~IM_COL32_A_MASK)
                     | (static_cast<ImU32>(coverage * opacity + 0.5f) << IM_COL32_A_SHIFT);
    }
}

void DrawGlass(ImDrawList* dl, ImVec2 min, ImVec2 max, float rounding, const Material& material, float amount)
{
    DrawGlassFill(dl, min, max, rounding, material.fill * amount);
    DrawGlassRim(dl, min, max, rounding, material, amount);
}

void DrawGlassWindow(ImDrawList* dl, ImVec2 min, ImVec2 max, float rounding)
{
    const Theme& theme = GetTheme();
    const Glass& glass = theme.glass;
    const float opacity = ImSaturate(glass.opacity);
    auto Tint = [&](float alpha) {
        const ImVec4& c = theme.color.windowBg;
        return ImGui::GetColorU32(ImVec4(c.x, c.y, c.z, alpha));
    };

    if (glass.backdrop != ImTextureID{}) {
        // Live glass: the part of your blurred texture that lies behind the window, then a tint.
        const ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImVec2 origin = glass.backdropMin;
        ImVec2 extent(glass.backdropMax.x - origin.x, glass.backdropMax.y - origin.y);
        if (extent.x <= 0.0f || extent.y <= 0.0f) {
            origin = viewport->Pos;
            extent = viewport->Size;
        }
        const ImVec2 uv0((min.x - origin.x) / extent.x, (min.y - origin.y) / extent.y);
        const ImVec2 uv1((max.x - origin.x) / extent.x, (max.y - origin.y) / extent.y);
        dl->AddImageRounded(glass.backdrop, min, max, uv0, uv1, White(1.0f), rounding);
        dl->AddRectFilled(min, max, Tint(glass.backdropTint), rounding);
    } else {
        // The flat base gives the light field anti-aliased corners. Skipped when translucent,
        // because two stacked layers would be more opaque than requested.
        if (!glass.light || opacity >= 1.0f)
            dl->AddRectFilled(min, max, Tint(opacity), rounding);
        if (glass.light)
            DrawLightField(dl, min, max, rounding, opacity);
    }
    DrawGlassRim(dl, min, max, rounding, theme.material.window);
}

} // namespace ui

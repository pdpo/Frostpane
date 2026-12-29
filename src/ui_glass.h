// ui_glass.h - the frosted-glass material: light field, translucent lifts and specular rims.
// Pure ImDrawList: no shaders or renderer calls.
#pragma once

#include "imgui.h"
#include "ui_theme.h"

namespace ui {

// Window background. Without a backdrop texture it draws the built-in light field, which was
// measured from the reference image. With one, it draws your blurred scene under a dark tint.
void DrawGlassWindow(ImDrawList* drawList, ImVec2 min, ImVec2 max, float rounding);

// A translucent surface: white lift plus rim. `amount` fades the whole surface.
void DrawGlass(ImDrawList* drawList, ImVec2 min, ImVec2 max, float rounding, const Material& material,
               float amount = 1.0f);

// The two halves of DrawGlass, for shapes that need something drawn in between.
void DrawGlassFill(ImDrawList* drawList, ImVec2 min, ImVec2 max, float rounding, float opacity,
                   ImDrawFlags corners = 0);
void DrawGlassRim(ImDrawList* drawList, ImVec2 min, ImVec2 max, float rounding, const Material& material,
                  float amount = 1.0f);

Material MixMaterial(const Material& a, const Material& b, float t);

} // namespace ui

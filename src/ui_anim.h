// ui_anim.h - frame-rate independent animation state, stored per widget ID.
#pragma once

#include <cmath>
#include <unordered_map>

#include "imgui.h"
#include "imgui_internal.h"

namespace ui::anim {

enum class Channel { Hover, Value, Open, Active, Count };

struct AnimState {
    float value[static_cast<int>(Channel::Count)] = {};
    int   frame[static_cast<int>(Channel::Count)] = {};
};

inline std::unordered_map<ImGuiID, AnimState>& States()
{
    static std::unordered_map<ImGuiID, AnimState> states;
    return states;
}

// Blend factor for this frame: the same curve at 30 or 240 FPS.
inline float Step(float speed)
{
    return 1.0f - std::exp(-speed * ImGui::GetIO().DeltaTime);
}

// Moves the stored value towards `target` and returns it.
// A widget that was not drawn last frame starts at `initial` (or at the target if initial < 0),
// so switching pages never replays stale animations.
inline float Animate(ImGuiID id, Channel channel, float target, float speed, float initial = -1.0f)
{
    constexpr float kSettled = 0.001f;
    AnimState& state = States()[id];
    const int c = static_cast<int>(channel);
    const int now = ImGui::GetFrameCount();

    if (state.frame[c] == 0 || state.frame[c] < now - 1)
        state.value[c] = initial < 0.0f ? target : initial;
    if (state.frame[c] != now) {   // advance once per frame, even if queried twice
        state.value[c] = ImLerp(state.value[c], target, Step(speed));
        if (std::fabs(state.value[c] - target) < kSettled)
            state.value[c] = target;
        state.frame[c] = now;
    }
    return state.value[c];
}

inline float EaseOut(float t)
{
    const float inverse = 1.0f - ImSaturate(t);
    return 1.0f - inverse * inverse * inverse;
}

inline ImVec4 Mix(const ImVec4& a, const ImVec4& b, float t) { return ImLerp(a, b, ImSaturate(t)); }

// Call when the ImGui context is destroyed and recreated.
inline void Reset() { States().clear(); }

} // namespace ui::anim

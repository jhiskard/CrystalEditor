// webassembly/src/ui/widgets/ui_color_utils.h
#pragma once

#include "../../atoms/domain/color.h"

#include <algorithm>
#include <imgui.h>

namespace ui::widgets {

/// Clamp helper (float 0..1).
inline float Clamp01(float v) {
    return std::max(0.0f, std::min(1.0f, v));
}

/// Convert domain color to ImGui color (ImVec4).
inline ImVec4 ToImVec4(const atoms::domain::Color4f& c) {
    return ImVec4(Clamp01(c.r), Clamp01(c.g), Clamp01(c.b), Clamp01(c.a));
}

/// Compute a readable text color (black/white) based on background luminance.
inline ImVec4 GetContrastTextColor(const ImVec4& bgColor) {
    float luminance = 0.299f * bgColor.x + 0.587f * bgColor.y + 0.114f * bgColor.z;
    return (luminance > 0.5f)
        ? ImVec4(0.0f, 0.0f, 0.0f, 1.0f)
        : ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
}

} // namespace ui::widgets

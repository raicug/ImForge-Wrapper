#include <imforge/animation.hpp>

#include <algorithm>
#include <cmath>

namespace imforge {
namespace {
float unit(float value) noexcept {
    return std::isfinite(value) ? std::clamp(value, 0.f, 1.f) : 0.f;
}

float dimension(float value) noexcept {
    return std::isfinite(value) ? std::max(0.f, value) : 0.f;
}
}

color mix(color a, color b, float t) noexcept {
    t = unit(t);
    const auto channel = [=](int shift) {
        const float x = static_cast<float>((a >> shift) & 255u);
        const float y = static_cast<float>((b >> shift) & 255u);
        return static_cast<unsigned>(std::lround(x + (y - x) * t));
    };
    return rgba(channel(IM_COL32_R_SHIFT), channel(IM_COL32_G_SHIFT), channel(IM_COL32_B_SHIFT), channel(IM_COL32_A_SHIFT));
}

color opacity(color value, float factor) noexcept {
    const auto a = static_cast<unsigned>(std::lround(static_cast<float>((value >> IM_COL32_A_SHIFT) & 255u) * unit(factor)));
    return (value & ~IM_COL32_A_MASK) | (a << IM_COL32_A_SHIFT);
}

rect rect::from_size(ImVec2 position, ImVec2 size) noexcept {
    return {position, {position.x + dimension(size.x), position.y + dimension(size.y)}};
}

bool rect::contains(ImVec2 point) const noexcept {
    return !empty() && point.x >= min.x && point.x < max.x && point.y >= min.y && point.y < max.y;
}

rect rect::inset(float amount) const noexcept { return inset({amount, amount}); }

rect rect::inset(ImVec2 amount) const noexcept {
    const ImVec2 c = center();
    const float x = std::min(amount.x, std::max(0.f, width()) * .5f);
    const float y = std::min(amount.y, std::max(0.f, height()) * .5f);
    return {{std::min(min.x + x, c.x), std::min(min.y + y, c.y)},
            {std::max(max.x - x, c.x), std::max(max.y - y, c.y)}};
}

rect rect::translated(ImVec2 offset) const noexcept {
    return {{min.x + offset.x, min.y + offset.y}, {max.x + offset.x, max.y + offset.y}};
}

rect rect::intersect(rect other) const noexcept {
    const ImVec2 start{std::max(min.x, other.min.x), std::max(min.y, other.min.y)};
    return {start, {std::max(start.x, std::min(max.x, other.max.x)), std::max(start.y, std::min(max.y, other.max.y))}};
}

ImVec2 resolve_size(ImVec2 requested, ImVec2 preferred) noexcept {
    const ImVec2 available = ImGui::GetContentRegionAvail();
    const auto resolve = [](float value, float fallback, float avail) {
        return std::max(1.f, dimension(value < 0.f ? avail + value : value == 0.f ? fallback : value));
    };
    return {resolve(requested.x, preferred.x, available.x), resolve(requested.y, preferred.y, available.y)};
}

float approach(float value, float target, float rate, float dt) noexcept {
    if (!(rate > 0.f) || !(dt > 0.f)) return value;
    return value + (target - value) * -std::expm1(-rate * dt);
}

float animation::update(float target, float rate) noexcept {
    value = approach(value, target, rate, ImGui::GetIO().DeltaTime);
    return value;
}

float ease(easing curve, float progress) noexcept {
    const float t = unit(progress);
    switch (curve) {
    case easing::ease_in: return t * t;
    case easing::ease_out: return t * (2.f - t);
    case easing::ease_in_out: return t * t * (3.f - 2.f * t);
    case easing::linear: return t;
    }
    return t;
}

ImVec2 interpolate(ImVec2 from, ImVec2 to, float progress) noexcept {
    const float t = unit(progress);
    return {std::lerp(from.x, to.x, t), std::lerp(from.y, to.y, t)};
}

tween::tween(float initial) noexcept { reset(initial); }

void tween::reset(float value) noexcept {
    if (!std::isfinite(value)) return;
    value_ = from_ = target_ = value;
    elapsed_ = duration_ = 0.0;
    playback_ = playback::once;
    running_ = false;
}

void tween::to(float target, float seconds, easing curve) noexcept {
    if (playback_ == playback::once && target == target_ && std::isfinite(seconds) && seconds > 0.f) return;
    play(value_, target, seconds, curve);
}

void tween::play(float from, float to, float seconds, easing curve, playback mode) noexcept {
    if (!std::isfinite(from) || !std::isfinite(to)) return;
    if (!std::isfinite(seconds) || seconds <= 0.f || from == to) {
        reset(to);
        return;
    }
    value_ = from_ = from;
    target_ = to;
    elapsed_ = 0.0;
    duration_ = seconds;
    curve_ = curve;
    playback_ = mode;
    running_ = true;
}

float tween::advance(float seconds) noexcept {
    if (!running_ || !std::isfinite(seconds) || seconds <= 0.f) return value_;
    elapsed_ += seconds;
    if (playback_ == playback::once && elapsed_ >= duration_) {
        value_ = target_;
        running_ = false;
        return value_;
    }
    const double cycle = playback_ == playback::ping_pong ? duration_ * 2.0 : duration_;
    if (playback_ != playback::once) elapsed_ = std::fmod(elapsed_, cycle);
    const double phase = elapsed_ > duration_ ? cycle - elapsed_ : elapsed_;
    value_ = std::lerp(from_, target_, ease(curve_, static_cast<float>(phase / duration_)));
    return value_;
}

float tween::update() noexcept {
    return ImGui::GetCurrentContext() ? advance(ImGui::GetIO().DeltaTime) : value_;
}

window::window(const char* name, bool* open, ImGuiWindowFlags flags) : visible_(ImGui::Begin(name, open, flags)) {}
window::~window() { ImGui::End(); }
child::child(const char* name, ImVec2 size, ImGuiChildFlags flags, ImGuiWindowFlags window_flags)
    : visible_(ImGui::BeginChild(name, size, flags, window_flags)) {}
child::~child() { ImGui::EndChild(); }
popup::popup(const char* name, ImGuiWindowFlags flags) : visible_(ImGui::BeginPopup(name, flags)) {}
popup::~popup() { if (visible_) ImGui::EndPopup(); }
group::group() { ImGui::BeginGroup(); }
group::~group() { ImGui::EndGroup(); }
id::id(const char* value) { ImGui::PushID(value); }
id::id(int value) { ImGui::PushID(value); }
id::id(const void* value) { ImGui::PushID(value); }
id::~id() { ImGui::PopID(); }
font::font(ImFont* value, float size) { ImGui::PushFont(value, size); }
font::~font() { ImGui::PopFont(); }
disabled::disabled(bool value) { ImGui::BeginDisabled(value); }
disabled::~disabled() { ImGui::EndDisabled(); }
clip::clip(rect area, bool intersect) { ImGui::PushClipRect(area.min, area.max, intersect); }
clip::~clip() { ImGui::PopClipRect(); }

style::~style() {
    if (vars_) ImGui::PopStyleVar(vars_);
    if (colors_) ImGui::PopStyleColor(colors_);
}

style& style::set(ImGuiCol index, color value) {
    ImGui::PushStyleColor(index, value);
    ++colors_;
    return *this;
}

style& style::set(ImGuiCol index, ImVec4 value) {
    ImGui::PushStyleColor(index, value);
    ++colors_;
    return *this;
}

style& style::var(ImGuiStyleVar index, float value) {
    ImGui::PushStyleVar(index, value);
    ++vars_;
    return *this;
}

style& style::var(ImGuiStyleVar index, ImVec2 value) {
    ImGui::PushStyleVar(index, value);
    ++vars_;
    return *this;
}

void theme::apply(ImGuiStyle& s) const noexcept {
    const auto set = [&](ImGuiCol index, color value) { s.Colors[index] = ImGui::ColorConvertU32ToFloat4(value); };
    s.WindowPadding = padding;
    s.FramePadding = {padding.x, padding.y * .65f};
    s.ItemSpacing = spacing;
    s.ItemInnerSpacing = {spacing.x * .75f, spacing.y};
    s.WindowRounding = s.ChildRounding = s.FrameRounding = s.PopupRounding = s.GrabRounding = s.TabRounding = rounding;
    s.WindowBorderSize = s.ChildBorderSize = s.PopupBorderSize = 1.f;
    s.FrameBorderSize = 0.f;
    set(ImGuiCol_Text, text);
    set(ImGuiCol_TextDisabled, muted);
    set(ImGuiCol_WindowBg, background);
    set(ImGuiCol_ChildBg, background);
    set(ImGuiCol_PopupBg, surface);
    set(ImGuiCol_Border, border);
    set(ImGuiCol_BorderShadow, rgba(0, 0, 0, 0));
    set(ImGuiCol_FrameBg, surface);
    set(ImGuiCol_FrameBgHovered, elevated);
    set(ImGuiCol_FrameBgActive, mix(elevated, accent, .15f));
    set(ImGuiCol_TitleBg, surface);
    set(ImGuiCol_TitleBgActive, elevated);
    set(ImGuiCol_TitleBgCollapsed, surface);
    set(ImGuiCol_MenuBarBg, surface);
    set(ImGuiCol_ScrollbarBg, background);
    set(ImGuiCol_ScrollbarGrab, border);
    set(ImGuiCol_ScrollbarGrabHovered, muted);
    set(ImGuiCol_ScrollbarGrabActive, accent);
    set(ImGuiCol_CheckMark, accent);
    set(ImGuiCol_SliderGrab, accent);
    set(ImGuiCol_SliderGrabActive, mix(accent, text, .2f));
    set(ImGuiCol_Button, surface);
    set(ImGuiCol_ButtonHovered, elevated);
    set(ImGuiCol_ButtonActive, mix(elevated, accent, .25f));
    set(ImGuiCol_Header, surface);
    set(ImGuiCol_HeaderHovered, elevated);
    set(ImGuiCol_HeaderActive, mix(elevated, accent, .25f));
    set(ImGuiCol_Separator, border);
    set(ImGuiCol_SeparatorHovered, accent);
    set(ImGuiCol_SeparatorActive, accent);
    set(ImGuiCol_ResizeGrip, opacity(accent, .25f));
    set(ImGuiCol_ResizeGripHovered, opacity(accent, .65f));
    set(ImGuiCol_ResizeGripActive, accent);
    set(ImGuiCol_Tab, surface);
    set(ImGuiCol_TabHovered, elevated);
    set(ImGuiCol_TabSelected, elevated);
    set(ImGuiCol_TabSelectedOverline, accent);
    set(ImGuiCol_TabDimmed, background);
    set(ImGuiCol_TabDimmedSelected, surface);
    set(ImGuiCol_TableHeaderBg, surface);
    set(ImGuiCol_TableBorderStrong, border);
    set(ImGuiCol_TableBorderLight, opacity(border, .6f));
    set(ImGuiCol_TableRowBg, rgba(0, 0, 0, 0));
    set(ImGuiCol_TableRowBgAlt, opacity(text, .035f));
    set(ImGuiCol_TextSelectedBg, opacity(accent, .35f));
    set(ImGuiCol_NavCursor, accent);
    set(ImGuiCol_DragDropTarget, accent);
    set(ImGuiCol_PlotLines, accent);
    set(ImGuiCol_PlotHistogram, accent);
}

void theme::apply() const noexcept { apply(ImGui::GetStyle()); }

}

#include <imforge/animation.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

namespace imforge {
namespace {
float unit(float value) noexcept {
    return std::isfinite(value) ? std::clamp(value, 0.f, 1.f) : 0.f;
}

float dimension(float value) noexcept {
    return std::isfinite(value) ? std::max(0.f, value) : 0.f;
}

float frame_delta() noexcept {
    return ImGui::GetCurrentContext() ? ImGui::GetIO().DeltaTime : 0.f;
}

constexpr float pi = std::numbers::pi_v<float>;

float sine_in(float t) noexcept { return 1.f - std::cos(t * pi * .5f); }
float quad_in(float t) noexcept { return t * t; }
float cubic_in(float t) noexcept { return t * t * t; }
float quart_in(float t) noexcept { return quad_in(quad_in(t)); }
float quint_in(float t) noexcept { return quart_in(t) * t; }
float circ_in(float t) noexcept { return 1.f - std::sqrt(1.f - t * t); }
float expo_in(float t) noexcept { return std::exp2(10.f * (t - 1.f)); }
float back_in(float t) noexcept { return t * t * (2.70158f * t - 1.70158f); }
float elastic_in(float t) noexcept {
    return -std::exp2(10.f * (t - 1.f)) * std::sin((10.f * t - 10.75f) * (2.f * pi / 3.f));
}

float bounce_out(float t) noexcept {
    constexpr float k = 7.5625f;
    constexpr float d = 2.75f;
    if (t < 1.f / d) return k * t * t;
    if (t < 2.f / d) { t -= 1.5f / d; return k * t * t + .75f; }
    if (t < 2.5f / d) { t -= 2.25f / d; return k * t * t + .9375f; }
    t -= 2.625f / d;
    return k * t * t + .984375f;
}

float bounce_in(float t) noexcept { return 1.f - bounce_out(1.f - t); }

float mirrored(float t, float (*in)(float) noexcept) noexcept {
    return t < .5f ? .5f * in(2.f * t) : 1.f - .5f * in(2.f * (1.f - t));
}

double cycle_length(double duration, playback mode) noexcept {
    return mode == playback::ping_pong ? 2.0 * duration : duration;
}

double playback_position(double time, double duration, playback mode) noexcept {
    return mode == playback::ping_pong && time > duration ? 2.0 * duration - time : time;
}

float bounded_float(double value) noexcept {
    constexpr double limit = std::numeric_limits<float>::max();
    return static_cast<float>(std::clamp(value, -limit, limit));
}

float animate_value(float from, float to, float progress) noexcept {
    return bounded_float(std::lerp(static_cast<double>(from), static_cast<double>(to), static_cast<double>(progress)));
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
    if (t == 0.f || t == 1.f) return t;
    switch (curve) {
    case easing::ease_in: return quad_in(t);
    case easing::ease_out: return t * (2.f - t);
    case easing::ease_in_out: return t * t * (3.f - 2.f * t);
    case easing::linear: return t;
    case easing::sine_in: return sine_in(t);
    case easing::sine_out: return 1.f - sine_in(1.f - t);
    case easing::sine_in_out: return mirrored(t, sine_in);
    case easing::cubic_in: return cubic_in(t);
    case easing::cubic_out: return 1.f - cubic_in(1.f - t);
    case easing::cubic_in_out: return mirrored(t, cubic_in);
    case easing::expo_in: return expo_in(t);
    case easing::expo_out: return 1.f - expo_in(1.f - t);
    case easing::expo_in_out: return mirrored(t, expo_in);
    case easing::back_in: return back_in(t);
    case easing::back_out: return 1.f - back_in(1.f - t);
    case easing::back_in_out: return mirrored(t, back_in);
    case easing::elastic_in: return elastic_in(t);
    case easing::elastic_out: return 1.f - elastic_in(1.f - t);
    case easing::elastic_in_out: return mirrored(t, elastic_in);
    case easing::bounce_in: return bounce_in(t);
    case easing::bounce_out: return bounce_out(t);
    case easing::bounce_in_out: return mirrored(t, bounce_in);
    case easing::hold: return 0.f;
    case easing::quad_in_out: return mirrored(t, quad_in);
    case easing::quart_in: return quart_in(t);
    case easing::quart_out: return 1.f - quart_in(1.f - t);
    case easing::quart_in_out: return mirrored(t, quart_in);
    case easing::quint_in: return quint_in(t);
    case easing::quint_out: return 1.f - quint_in(1.f - t);
    case easing::quint_in_out: return mirrored(t, quint_in);
    case easing::circ_in: return circ_in(t);
    case easing::circ_out: return 1.f - circ_in(1.f - t);
    case easing::circ_in_out: return mirrored(t, circ_in);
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
    paused_ = false;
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
    paused_ = false;
}

float tween::advance(float seconds) noexcept {
    if (!running() || !std::isfinite(seconds) || seconds <= 0.f) return value_;
    elapsed_ += seconds;
    if (playback_ == playback::once && elapsed_ >= duration_) {
        value_ = target_;
        running_ = false;
        return value_;
    }
    if (playback_ != playback::once) elapsed_ = std::fmod(elapsed_, cycle_length(duration_, playback_));
    const double phase = playback_position(elapsed_, duration_, playback_);
    value_ = animate_value(from_, target_, ease(curve_, static_cast<float>(phase / duration_)));
    return value_;
}

float tween::update() noexcept {
    return advance(frame_delta());
}

bool timeline::play(std::span<const keyframe> frames, playback mode, float delay) {
    if (frames.empty() || !std::isfinite(delay) || delay < 0.f) return false;
    float last = -1.f;
    for (const auto& frame : frames) {
        if (!std::isfinite(frame.time) || frame.time < 0.f || frame.time <= last || !std::isfinite(frame.value)) return false;
        last = frame.time;
    }
    frames_ = std::vector<keyframe>(frames.begin(), frames.end());
    elapsed_ = 0.0;
    delay_ = delay;
    mode_ = mode;
    value_ = frames_.front().value;
    paused_ = false;
    return true;
}

float timeline::duration() const noexcept { return frames_.empty() ? 0.f : frames_.back().time; }

float timeline::position() const noexcept { return static_cast<float>(playback_position(elapsed_, duration(), mode_)); }

bool timeline::running() const noexcept {
    const float length = duration();
    return !paused_ && (delay_ > 0.0 || (length > 0.f && (mode_ != playback::once || elapsed_ < length)));
}

float timeline::sample(float seconds) const noexcept {
    if (frames_.empty() || !std::isfinite(seconds)) return value_;
    const auto next = std::upper_bound(frames_.begin(), frames_.end(), seconds,
                                       [](float time, const keyframe& frame) { return time < frame.time; });
    if (next == frames_.begin()) return frames_.front().value;
    if (next == frames_.end()) return frames_.back().value;
    const auto& previous = *(next - 1);
    const float t = (seconds - previous.time) / (next->time - previous.time);
    return animate_value(previous.value, next->value, ease(next->curve, t));
}

float timeline::seek(float seconds) noexcept {
    if (!std::isfinite(seconds)) return value_;
    elapsed_ = std::clamp(seconds, 0.f, duration());
    delay_ = 0.0;
    value_ = sample(position());
    return value_;
}

float timeline::advance(float seconds) noexcept {
    if (!running() || !std::isfinite(seconds) || seconds <= 0.f) return value_;
    const double used_delay = std::min<double>(delay_, seconds);
    delay_ -= used_delay;
    elapsed_ += seconds - used_delay;
    const double length = duration();
    if (mode_ == playback::once || length == 0.0) elapsed_ = std::min(elapsed_, length);
    else elapsed_ = std::fmod(elapsed_, cycle_length(length, mode_));
    value_ = sample(position());
    return value_;
}

float timeline::update() noexcept { return advance(frame_delta()); }

spring::spring(float initial) noexcept { reset(initial); }

void spring::reset(float value) noexcept {
    if (!std::isfinite(value)) return;
    value_ = target_ = value;
    velocity_ = 0.f;
}

void spring::to(float target) noexcept {
    if (std::isfinite(target)) target_ = target;
}

float spring::advance(float seconds, spring_settings settings) noexcept {
    if (settled() || !std::isfinite(seconds) || seconds <= 0.f || !std::isfinite(settings.frequency) || settings.frequency <= 0.f ||
        !std::isfinite(settings.damping) || settings.damping < 0.f) return value_;

    // Solve the damped oscillator over the whole step so a dropped frame needs no substeps.
    const double omega = 2.0 * std::numbers::pi * settings.frequency;
    const double damping = settings.damping;
    const double x = static_cast<double>(value_) - target_;
    const double v = velocity_;
    double displacement, speed;
    if (damping < 1.0 - .0001) {
        const double decay = damping * omega;
        const double frequency = omega * std::sqrt(1.0 - damping * damping);
        const double sin = std::sin(frequency * seconds) / frequency;
        const double cos = std::cos(frequency * seconds);
        const double attenuation = std::exp(-decay * seconds);
        displacement = attenuation * (x * cos + (v + decay * x) * sin);
        speed = attenuation * (v * cos - (decay * v + omega * omega * x) * sin);
    } else if (damping > 1.0 + .0001) {
        const double root = damping + std::sqrt(damping * damping - 1.0);
        const double slow = -omega / root, fast = -omega * root;
        const double a = (v - fast * x) / (slow - fast);
        const double a_step = a * std::exp(slow * seconds);
        const double b_step = (x - a) * std::exp(fast * seconds);
        displacement = a_step + b_step;
        speed = slow * a_step + fast * b_step;
    } else {
        const double slope = v + omega * x;
        const double attenuation = std::exp(-omega * seconds);
        displacement = attenuation * (x + slope * seconds);
        speed = attenuation * (v - omega * slope * seconds);
    }

    if (damping > 0.0 && std::abs(displacement) <= dimension(settings.distance_tolerance) &&
        std::abs(speed) <= dimension(settings.velocity_tolerance)) {
        reset(target_);
    } else {
        value_ = bounded_float(target_ + displacement);
        velocity_ = bounded_float(speed);
    }
    return value_;
}

float spring::update(spring_settings settings) noexcept { return advance(frame_delta(), settings); }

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

theme theme::preset(palette choice) noexcept {
    theme t;
    if (choice == palette::paper) {
        t.background = rgba(247,246,242);
        t.surface = rgba(232,231,226);
        t.elevated = rgba(215,216,213);
        t.border = rgba(180,182,180);
        t.text = rgba(26,31,40);
        t.muted = rgba(80,89,99);
        t.accent = rgba(42,91,190);
        t.success = rgba(18,117,86);
        t.warning = rgba(157,91,12);
        t.error = rgba(182,43,60);
    } else if (choice == palette::lagoon) {
        t.background = rgba(12,24,29);
        t.surface = rgba(21,39,46);
        t.elevated = rgba(31,55,62);
        t.border = rgba(51,77,83);
        t.text = rgba(229,246,243);
        t.muted = rgba(145,177,182);
        t.accent = rgba(77,211,179);
    }
    return t;
}

theme theme::scaled(float factor) const noexcept {
    theme t = *this;
    if (!std::isfinite(factor) || factor <= 0.f) return t;
    t.padding = {padding.x * factor, padding.y * factor};
    t.spacing = {spacing.x * factor, spacing.y * factor};
    t.rounding *= factor;
    if (panel_rounding >= 0.f) t.panel_rounding *= factor;
    t.scale *= factor;
    t.heading_size *= factor;
    t.body_size *= factor;
    return t;
}

void theme::apply(ImGuiStyle& s) const noexcept {
    const auto set = [&](ImGuiCol index, color value) { s.Colors[index] = ImGui::ColorConvertU32ToFloat4(value); };
    s.WindowPadding = padding;
    s.FramePadding = {padding.x, padding.y * .65f};
    s.ItemSpacing = spacing;
    s.ItemInnerSpacing = {spacing.x * .75f, spacing.y};
    s.WindowRounding = s.ChildRounding = s.FrameRounding = s.PopupRounding = s.GrabRounding = s.TabRounding = rounding;
    if (panel_rounding >= 0.f) s.WindowRounding = s.ChildRounding = s.PopupRounding = panel_rounding;
    if (body_size > 0.f) s.FontSizeBase = body_size;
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

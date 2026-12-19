#include <imforge/widgets.hpp>
#include <imforge/animation.hpp>
#include <cctype>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <type_traits>

namespace imforge {
namespace {
constexpr float pi = std::numbers::pi_v<float>;

float clamp_unit(float value) noexcept { return std::isfinite(value) ? std::clamp(value, 0.f, 1.f) : 0.f; }

float height(const control_style& s) noexcept { return std::max(s.height, ImGui::GetFontSize() + s.padding.y * 2.f); }
float text_width(std::string_view value) noexcept { return value.empty() ? 0.f : ImGui::CalcTextSize(value.data(), value.data() + value.size()).x; }

// Store scalar channels in the owning window. No global cache or context hooks.
float transition(const item_state& item, const char* channel, float target, const control_style& s, bool snap = false) {
    id owner(static_cast<int>(item.id));
    id property(channel);
    auto* storage = ImGui::GetStateStorage();
    const auto from_key = ImGui::GetID("from");
    const auto goal_key = ImGui::GetID("goal");
    const auto time_key = ImGui::GetID("time");
    const float now = static_cast<float>(ImGui::GetTime());
    const float goal = storage->GetFloat(goal_key, target);
    const float start = storage->GetFloat(time_key, -1.f);
    const float duration = s.animation.duration;
    const bool reset = snap || start < 0.f || !(duration > 0.f);
    const float from = storage->GetFloat(from_key, goal);
    const float value = reset ? target : from + (goal - from) *
        ease(s.animation.curve, clamp_unit((now - start) / duration));
    if (start < 0.f || goal != target || (reset && from != target)) {
        storage->SetFloat(from_key, value);
        storage->SetFloat(goal_key, target);
        storage->SetFloat(time_key, now);
    }
    return clamp_unit(value);
}

float focus_amount(const item_state& item, const control_style& s) {
    return transition(item, "focus", item.focused ? 1.f : 0.f, s);
}

void frame(const painter& draw, const item_state& item, const control_style& s, color fill) {
    draw.fill_rect(item.bounds, fill, s.rounding);
    const color border = mix(s.border, s.accent, focus_amount(item, s));
    if (s.border_width > 0.f) draw.stroke_rect(item.bounds.inset(s.border_width * .5f), border, std::max(0.f, s.rounding - s.border_width * .5f), s.border_width);
}

color interaction_fill(const item_state& item, const control_style& s) noexcept {
    const float hover = transition(item, "hover", item.hovered ? 1.f : 0.f, s);
    const float press = transition(item, "press", item.active ? 1.f : 0.f, s);
    return mix(mix(s.fill, s.hovered, hover), s.active, press);
}

void focus_ring(const painter& draw, const item_state& item, const control_style& s) {
    const float amount = focus_amount(item, s);
    if (amount > 0.f) draw.stroke_rect(item.bounds.inset(.5f), opacity(s.accent, amount), s.rounding);
}

int direction(const item_state& item) {
    if (!item.focused) return 0;
    if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow) || ImGui::IsKeyPressed(ImGuiKey_DownArrow)) return -1;
    if (ImGui::IsKeyPressed(ImGuiKey_RightArrow) || ImGui::IsKeyPressed(ImGuiKey_UpArrow)) return 1;
    return 0;
}

bool mouse_drag(const item_state& item) noexcept {
    return item.active && ImGui::IsMouseDown(ImGuiMouseButton_Left);
}

float fraction(double value, double min, double max) noexcept {
    if (max <= min || !std::isfinite(value)) return 0.f;
    return clamp_unit(static_cast<float>((value - min) / (max - min)));
}

rect slider_track(rect bounds, const control_style& s) noexcept {
    const float pad = std::min(std::max(0.f, s.padding.x), std::max(0.f, bounds.width() * .25f));
    const float h = std::min(5.f * s.scale, std::max(1.f, bounds.height() * .2f));
    const float y = std::max(bounds.min.y, bounds.max.y - s.padding.y - h - 2.f);
    return rect::from_size({bounds.min.x + pad, y}, {std::max(1.f, bounds.width() - pad * 2.f), h});
}

void slider_draw(const item_state& item, std::string_view name, std::string_view value, float low, float high, bool range, const control_style& s) {
    if (!item.visible) return;
    painter draw;
    const rect track = slider_track(item.bounds, s);
    const rect captions{{track.min.x, item.bounds.min.y}, {track.max.x, std::max(item.bounds.min.y, track.min.y - 2.f)}};
    const float value_width = std::min(captions.width(), text_width(value) + 3.f);
    draw.text({captions.min, {captions.max.x - value_width, captions.max.y}}, name, s.text, align::start);
    draw.text({{captions.max.x - value_width, captions.min.y}, captions.max}, value, s.muted, align::end);
    draw.fill_rect(track, s.track, 3.f);
    const float a = track.min.x + track.width() * low;
    const float b = track.min.x + track.width() * high;
    if (b > a) draw.fill_rect({{a, track.min.y}, {b, track.max.y}}, s.accent, 3.f);
    const float radius = (item.active ? 5.f : 4.f) * s.scale;
    if (range) draw.circle({a, track.center().y}, radius, s.text);
    draw.circle({b, track.center().y}, radius, s.text);
    focus_ring(draw, item, s);
}

template <class T>
bool slider_impl(const char* name, T& value, T min, T max, ImVec2 size, const char* format, const control_style& s) {
    if (max < min) std::swap(min, max);
    const double lo = static_cast<double>(min), hi = static_cast<double>(max);
    const item_state item = interact(name, resolve_size(size, {ImGui::CalcItemWidth(), height(s) + 12.f * s.scale}));
    const rect track = slider_track(item.bounds, s);
    double next = std::isfinite(static_cast<double>(value)) ? std::clamp(static_cast<double>(value), lo, hi) : lo;
    bool changed = false;
    if (std::isfinite(lo) && std::isfinite(hi) && hi > lo) {
        bool edit = false;
        if (mouse_drag(item)) {
            next = lo + (hi - lo) * clamp_unit((ImGui::GetMousePos().x - track.min.x) / track.width());
            edit = true;
        } else if (const int key = direction(item)) {
            const double step = std::is_integral_v<T> ? 1.0 : (hi - lo) * (ImGui::GetIO().KeyShift ? .1 : .01);
            next += step * key;
            edit = true;
        }
        if (edit) {
            next = std::clamp(next, lo, hi);
            if constexpr (std::is_integral_v<T>) next = std::round(next);
            const T result = static_cast<T>(next);
            changed = result != value;
            if (changed) value = result;
        }
    }
    if (!item.visible) return changed;
    char buffer[64]{};
    if constexpr (std::is_integral_v<T>) std::snprintf(buffer, sizeof(buffer), format ? format : "%d", value);
    else std::snprintf(buffer, sizeof(buffer), format ? format : "%.2f", static_cast<double>(value));
    slider_draw(item, label(name), buffer, 0.f, s.blend >= 0.f ? clamp_unit(s.blend) : transition(item, "value", fraction(value, lo, hi), s, mouse_drag(item)), false, s);
    return changed;
}

void native_style(style& scope, const control_style& s) {
    scope.var(ImGuiStyleVar_FrameRounding, s.rounding).var(ImGuiStyleVar_FramePadding, s.padding).var(ImGuiStyleVar_FrameBorderSize, s.border_width)
         .set(ImGuiCol_FrameBg, s.fill).set(ImGuiCol_FrameBgHovered, s.hovered).set(ImGuiCol_FrameBgActive, s.active)
         .set(ImGuiCol_Button, s.fill).set(ImGuiCol_ButtonHovered, s.hovered).set(ImGuiCol_ButtonActive, s.active)
         .set(ImGuiCol_Text, s.text).set(ImGuiCol_Border, s.border).set(ImGuiCol_CheckMark, s.accent);
}
}

control_style control_style::from(const theme& t) noexcept {
    control_style out;
    out.animation = t.motion;
    out.scale = t.scale;
    out.height *= t.scale;
    out.check_thickness *= t.scale;
    out.border_width *= t.scale;
    if (t.body_size > 0.f) out.height = t.body_size + t.padding.y * 1.75f;
    out.fill = t.surface;
    out.hovered = t.elevated;
    out.active = mix(t.elevated, t.accent, .22f);
    out.border = t.border;
    out.text = t.text;
    out.muted = t.muted;
    out.accent = t.accent;
    out.track = t.elevated;
    out.rounding = t.rounding;
    out.padding = {t.padding.x, t.padding.y * .65f};
    return out;
}

std::string_view label(const char* value) noexcept {
    if (!value) return {};
    const std::string_view text(value);
    const auto suffix = text.find("##");
    return text.substr(0, suffix);
}

item_state interact(const char* name, ImVec2 size, ImGuiButtonFlags flags) {
    size = {std::max(1.f, size.x), std::max(1.f, size.y)};
    const bool pressed = ImGui::InvisibleButton(name, size, flags);
    return {{ImGui::GetItemRectMin(), ImGui::GetItemRectMax()}, ImGui::GetItemID(), pressed, ImGui::IsItemHovered(),
            ImGui::IsItemActive(), ImGui::IsItemFocused(), ImGui::IsItemVisible(), ImGui::IsItemActivated()};
}

bool button(const char* name, ImVec2 size, const control_style& s) {
    const auto text = label(name);
    const auto item = interact(name, resolve_size(size, {text_width(text) + s.padding.x * 2.f, height(s)}));
    if (item.visible) {
        painter draw;
        frame(draw, item, s, interaction_fill(item, s));
        draw.text(item.bounds.inset({s.padding.x, 0.f}), text, s.text, align::center);
    }
    return item.pressed;
}

bool selectable(const char* name, bool selected, ImVec2 size, const control_style& s) {
    const auto item = interact(name, resolve_size(size, {ImGui::CalcItemWidth(), height(s)}));
    if (item.visible) {
        painter draw;
        const float k = transition(item, "selected", selected ? 1.f : 0.f, s);
        const float hover = transition(item, "highlight", item.hovered || item.active ? 1.f : 0.f, s);
        const color fill = interaction_fill(item, s);
        draw.fill_rect(item.bounds, opacity(mix(fill, s.accent, .28f * k), std::max(k, hover)), s.rounding);
        if (k > 0.f) {
            const float h = item.bounds.height() * .5f * k;
            draw.fill_rect(rect::from_size({item.bounds.min.x + 2.f, item.bounds.center().y - h * .5f}, {2.f, h}), s.accent, 1.f);
        }
        draw.text(item.bounds.inset({s.padding.x, 0.f}), label(name), selected ? s.text : s.muted, align::start);
        focus_ring(draw, item, s);
    }
    return item.pressed;
}

bool image_button(const char* name, texture image, ImVec2 size, ImVec2 uv_min, ImVec2 uv_max, color ink, const control_style& s) {
    const auto item = interact(name, resolve_size(size, {height(s), height(s)}));
    if (item.visible) {
        painter draw;
        frame(draw, item, s, interaction_fill(item, s));
        draw.image(image, item.bounds.inset(s.padding), uv_min, uv_max, ink, std::max(0.f, s.rounding - s.padding.y));
    }
    return item.pressed;
}

bool checkbox(const char* name, bool& value, ImVec2 size, const control_style& s) {
    const auto text = label(name);
    const float h = height(s);
    const auto item = interact(name, resolve_size(size, {text_width(text) + h + s.padding.x, h}));
    if (item.pressed) value = !value;
    if (!item.visible) return item.pressed;
    painter draw;
    const float preferred = s.check_size > 0.f ? s.check_size : std::min(18.f * s.scale, item.bounds.height() - 4.f);
    const float side = std::max(1.f, std::min({preferred, item.bounds.height(), item.bounds.width()}));
    const rect box = rect::from_size({item.bounds.min.x, item.bounds.center().y - side * .5f}, {side, side});
    const float k = s.blend >= 0.f ? clamp_unit(s.blend) : transition(item, "value", value ? 1.f : 0.f, s);
    draw.fill_rect(box, mix(interaction_fill(item, s), s.accent, k), std::min(s.rounding, 4.f));
    if (k < 1.f && s.border_width > 0.f)
        draw.stroke_rect(box.inset(s.border_width * .5f), opacity(s.border, 1.f - k), std::min(s.rounding, 4.f), s.border_width);
    if (k > 0.f) {
        const std::array<ImVec2, 3> tick{{{box.min.x + side * .22f, box.min.y + side * .51f},
                                        {box.min.x + side * .43f, box.min.y + side * .72f},
                                        {box.min.x + side * .79f, box.min.y + side * .29f}}};
        if (s.check_thickness > 0.f) draw.stroke(tick, opacity(s.check, k), false, s.check_thickness);
    }
    draw.text({{box.max.x + s.padding.x * .7f, item.bounds.min.y}, item.bounds.max}, text, s.text, align::start);
    focus_ring(draw, item, s);
    return item.pressed;
}

bool toggle(const char* name, bool& value, ImVec2 size, const control_style& s) {
    const auto text = label(name);
    const auto item = interact(name, resolve_size(size, {text_width(text) + 38.f * s.scale + s.padding.x, height(s)}));
    if (item.pressed) value = !value;
    if (!item.visible) return item.pressed;
    painter draw;
    const float h = std::max(1.f, std::min({18.f * s.scale, item.bounds.height() - 4.f, item.bounds.width() * .5f}));
    const float w = h * 1.85f;
    const rect track = rect::from_size({item.bounds.max.x - w, item.bounds.center().y - h * .5f}, {w, h});
    const float k = s.blend >= 0.f ? clamp_unit(s.blend) : transition(item, "value", value ? 1.f : 0.f, s);
    draw.fill_rect(track, mix(interaction_fill(item, s), s.accent, k), h * .5f);
    if (k < 1.f && s.border_width > 0.f)
        draw.stroke_rect(track.inset(s.border_width * .5f), opacity(s.border, 1.f - k), h * .5f, s.border_width);
    draw.circle({track.min.x + h * .5f + (w - h) * k, track.center().y}, std::max(.5f, h * .5f - 3.f * s.scale), s.text);
    draw.text({item.bounds.min, {track.min.x - s.padding.x * .7f, item.bounds.max.y}}, text, s.text, align::start);
    focus_ring(draw, item, s);
    return item.pressed;
}

bool radio(const char* name, bool selected, ImVec2 size, const control_style& s) {
    const auto text = label(name);
    const auto item = interact(name, resolve_size(size, {text_width(text) + 18.f * s.scale + s.padding.x, height(s)}));
    if (!item.visible) return item.pressed;
    painter draw;
    const float radius = std::max(.5f, std::min({8.f * s.scale, item.bounds.height() * .5f - 2.f, item.bounds.width() * .5f}));
    const ImVec2 center{item.bounds.min.x + radius, item.bounds.center().y};
    draw.circle(center, radius, interaction_fill(item, s));
    const float k = transition(item, "selected", selected ? 1.f : 0.f, s);
    draw.circle(center, radius, mix(s.border, s.accent, k), false);
    if (k > 0.f) draw.circle(center, std::max(.5f, radius * .5f * k), s.accent);
    draw.text({{center.x + radius + s.padding.x * .7f, item.bounds.min.y}, item.bounds.max}, text, s.text, align::start);
    focus_ring(draw, item, s);
    return item.pressed;
}

bool slider(const char* name, float& value, float min, float max, ImVec2 size, const char* format, const control_style& s) {
    return slider_impl(name, value, min, max, size, format, s);
}

bool slider(const char* name, int& value, int min, int max, ImVec2 size, const char* format, const control_style& s) {
    return slider_impl(name, value, min, max, size, format, s);
}

bool range_slider(const char* name, float& low, float& high, float min, float max, ImVec2 size, const control_style& s) {
    if (max < min) std::swap(min, max);
    const auto item = interact(name, resolve_size(size, {ImGui::CalcItemWidth(), height(s) + 12.f * s.scale}));
    const auto track = slider_track(item.bounds, s);
    bool changed = false;
    if (std::isfinite(min) && std::isfinite(max) && max > min) {
        float a = std::isfinite(low) ? std::clamp(low, min, max) : min;
        float b = std::isfinite(high) ? std::clamp(high, min, max) : max;
        if (a > b) std::swap(a, b);
        bool edit = false;
        if (mouse_drag(item)) {
            const float t = clamp_unit((ImGui::GetMousePos().x - track.min.x) / track.width());
            ImGuiStorage* storage = ImGui::GetStateStorage();
            const float v = std::lerp(min, max, t);
            int handle = storage->GetInt(item.id, 1);
            if (item.activated)
                handle = a == b ? -1 : (std::abs(v - a) < std::abs(v - b) ? 0 : 1);
            if (handle == -1 && v != a) handle = v < a ? 0 : 1;
            storage->SetInt(item.id, handle);
            if (handle == 0) a = std::min(v, b); else b = std::max(v, a);
            edit = true;
        } else if (const int key = direction(item)) {
            const float step = (max - min) * .01f * static_cast<float>(key);
            if (ImGui::GetIO().KeyShift) b = std::clamp(b + step, a, max); else a = std::clamp(a + step, min, b);
            edit = true;
        }
        if (edit) { changed = a != low || b != high; low = a; high = b; }
    }
    if (!item.visible) return changed;
    char buffer[80]{};
    std::snprintf(buffer, sizeof(buffer), "%.2f - %.2f", static_cast<double>(low), static_cast<double>(high));
    slider_draw(item, label(name), buffer, transition(item, "low", fraction(low, min, max), s, mouse_drag(item)),
                transition(item, "high", fraction(high, min, max), s, mouse_drag(item)), true, s);
    return changed;
}

bool knob(const char* name, float& value, float min, float max, ImVec2 size, const char* format, const control_style& s) {
    if (max < min) std::swap(min, max);
    const auto item = interact(name, resolve_size(size, {std::max(72.f, text_width(label(name)) + s.padding.x * 2.f), 92.f}));
    bool changed = false;
    if (std::isfinite(min) && std::isfinite(max) && max > min) {
        const float base = std::isfinite(value) ? std::clamp(value, min, max) : min;
        float v = base;
        if (mouse_drag(item) && !item.activated) {
            const auto delta = ImGui::GetIO().MouseDelta;
            v += (delta.x - delta.y) * (max - min) / (ImGui::GetIO().KeyShift ? 1000.f : 160.f);
        } else if (const int key = direction(item)) v += (max - min) * .01f * static_cast<float>(key);
        if (v != base) { v = std::clamp(v, min, max); changed = v != value; value = v; }
    }
    if (!item.visible) return changed;
    painter draw;
    const float font_height = ImGui::GetFontSize();
    const float r = std::max(1.f, std::min(item.bounds.width() * .5f - 6.f, (item.bounds.height() - font_height * 2.f - 8.f) * .5f));
    const ImVec2 center{item.bounds.center().x, item.bounds.min.y + r + 4.f};
    const float start = pi * .75f, end = pi * 2.25f;
    const float angle = start + (end - start) * fraction(value, min, max);
    draw.circle(center, std::max(1.f, r - 5.f), interaction_fill(item, s));
    draw.arc(center, r, start, end, s.track, 3.f, 36);
    if (angle > start) draw.arc(center, r, start, angle, s.accent, 3.f, 36);
    draw.line({center.x + std::cos(angle) * r * .32f, center.y + std::sin(angle) * r * .32f},
              {center.x + std::cos(angle) * r * .68f, center.y + std::sin(angle) * r * .68f}, s.text, 2.f);
    const float text_y = center.y + r + 3.f;
    char buffer[64]{};
    std::snprintf(buffer, sizeof(buffer), format ? format : "%.2f", static_cast<double>(value));
    draw.text(rect::from_size({item.bounds.min.x, text_y}, {item.bounds.width(), font_height}), buffer, s.text, align::center);
    draw.text({{item.bounds.min.x, text_y + font_height}, item.bounds.max}, label(name), s.muted, align::center);
    focus_ring(draw, item, s);
    return changed;
}

bool segmented(const char* name, std::span<const char* const> options, int& selected, ImVec2 size, const control_style& s) {
    if (options.empty()) return false;
    id scope(name);
    group block;
    size = resolve_size(size, {ImGui::CalcItemWidth(), height(s)});
    const float gap = std::min(3.f, size.x / static_cast<float>(options.size()) * .2f);
    const float width = std::max(1.f, (size.x - gap * static_cast<float>(options.size() - 1)) / static_cast<float>(options.size()));
    bool changed = false;
    for (std::size_t i = 0; i < options.size(); ++i) {
        if (i) ImGui::SameLine(0.f, gap);
        id option(static_cast<int>(i));
        const auto item = interact("##segment", {width, size.y});
        if (item.pressed && selected != static_cast<int>(i)) { selected = static_cast<int>(i); changed = true; }
        if (item.visible) {
            painter draw;
            const float k = transition(item, "selected", selected == static_cast<int>(i) ? 1.f : 0.f, s);
            frame(draw, item, s, mix(interaction_fill(item, s), s.accent, .35f * k));
            const auto center = item.bounds.center();
            const float y = item.bounds.max.y - 2.f;
            if (k > 0.f) draw.line({center.x - width * .32f * k, y}, {center.x + width * .32f * k, y}, s.accent, 2.f);
            draw.text(item.bounds.inset({2.f, 0.f}), label(options[i]), selected == static_cast<int>(i) ? s.text : s.muted, align::center);
        }
    }
    return changed;
}

void progress(float fraction_value, ImVec2 size, std::string_view overlay, const control_style& s) {
    size = resolve_size(size, {ImGui::CalcItemWidth(), height(s) * .65f});
    const rect bounds = rect::from_size(ImGui::GetCursorScreenPos(), size);
    ImGui::Dummy(size);
    if (!ImGui::IsItemVisible()) return;
    painter draw;
    draw.fill_rect(bounds, s.track, s.rounding);
    const float t = clamp_unit(fraction_value);
    if (t > 0.f) draw.fill_rect(rect::from_size(bounds.min, {bounds.width() * t, bounds.height()}), s.accent, s.rounding);
    draw.text(bounds, overlay, s.text, align::center);
}

bool input(const char* name, std::span<char> buffer, const char* hint, float width, ImGuiInputTextFlags flags, const control_style& s) {
    if (buffer.empty()) return false;
    buffer.back() = '\0';
    style scope;
    native_style(scope, s);
    if (width != 0.f) ImGui::SetNextItemWidth(width);
    return hint ? ImGui::InputTextWithHint(name, hint, buffer.data(), buffer.size(), flags) : ImGui::InputText(name, buffer.data(), buffer.size(), flags);
}

bool combo(const char* name, std::span<const char* const> options, int& selected, float width, const control_style& s) {
    style scope;
    native_style(scope, s);
    if (width != 0.f) ImGui::SetNextItemWidth(width);
    const char* preview = selected >= 0 && static_cast<std::size_t>(selected) < options.size() ? options[static_cast<std::size_t>(selected)] : "";
    bool changed = false;
    if (ImGui::BeginCombo(name, preview ? preview : "")) {
        for (std::size_t i = 0; i < options.size(); ++i) {
            id entry(static_cast<int>(i));
            const bool active = selected == static_cast<int>(i);
            if (ImGui::Selectable(options[i] ? options[i] : "", active) && !active) { selected = static_cast<int>(i); changed = true; }
            if (active) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }
    return changed;
}

bool search_combo(const char* name, std::span<const char* const> options, int& selected,
                  std::span<char> filter, float width, const control_style& s) {
    if (filter.empty()) return combo(name, options, selected, width, s);
    style scope;
    native_style(scope, s);
    if (width != 0.f) ImGui::SetNextItemWidth(width);
    const char* preview = selected >= 0 && static_cast<std::size_t>(selected) < options.size() ? options[selected] : "";
    if (!ImGui::BeginCombo(name, preview ? preview : "")) return false;
    if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
    const bool submit = input("##query", filter, "Search", -1.f, ImGuiInputTextFlags_EnterReturnsTrue, s);
    const std::string_view query(filter.data());
    bool changed = false, found = false;
    for (std::size_t i = 0; i < options.size(); ++i) {
        const auto text = label(options[i]);
        if (!query.empty() && std::search(text.begin(), text.end(), query.begin(), query.end(),
            [](unsigned char a, unsigned char b) { return std::tolower(a) == std::tolower(b); }) == text.end()) continue;
        const bool accept = submit && !found;
        found = true;
        id entry(static_cast<int>(i));
        if (ImGui::Selectable(options[i] ? options[i] : "", selected == static_cast<int>(i)) || accept) {
            if (accept) ImGui::CloseCurrentPopup();
            changed = selected != static_cast<int>(i);
            selected = static_cast<int>(i);
            filter.front() = 0;
            break;
        }
    }
    if (!found) ImGui::TextDisabled("No matches");
    ImGui::EndCombo();
    return changed;
}

bool keybind(const char* name, key_binding& binding, ImVec2 size, const control_style& s) {
    const auto item = interact(name, resolve_size(size, {ImGui::CalcItemWidth(), height(s)}));
    bool changed = false;
    if (item.pressed) binding.capturing = !binding.capturing;
    else if (binding.capturing) {
        if (!ImGui::IsWindowFocused() || (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !item.hovered) || ImGui::IsKeyPressed(ImGuiKey_Escape, false))
            binding.capturing = false;
        else if (ImGui::IsKeyPressed(ImGuiKey_Backspace, false) || ImGui::IsKeyPressed(ImGuiKey_Delete, false)) {
            changed = binding.chord != 0;
            binding.chord = 0;
            binding.capturing = false;
        } else {
            for (int key = ImGuiKey_Tab; key < ImGuiKey_GamepadStart; ++key) {
                if (key >= ImGuiKey_LeftCtrl && key <= ImGuiKey_RightSuper) continue;
                if (!ImGui::IsKeyPressed(static_cast<ImGuiKey>(key), false)) continue;
                const ImGuiKeyChord chord = ImGui::GetIO().KeyMods | key;
                changed = chord != binding.chord;
                binding.chord = chord;
                binding.capturing = false;
                break;
            }
        }
    }
    if (item.visible) {
        char buffer[96]{};
        const int key = binding.chord & ~ImGuiMod_Mask_;
        if (binding.capturing) std::snprintf(buffer, sizeof(buffer), "Press a key...");
        else if (key < ImGuiKey_Tab || key >= ImGuiKey_GamepadStart) std::snprintf(buffer, sizeof(buffer), "None");
        else {
            std::snprintf(buffer, sizeof(buffer), "%s%s%s%s%s",
                binding.chord & ImGuiMod_Ctrl ? "Ctrl+" : "", binding.chord & ImGuiMod_Shift ? "Shift+" : "",
                binding.chord & ImGuiMod_Alt ? "Alt+" : "", binding.chord & ImGuiMod_Super ? "Super+" : "",
                ImGui::GetKeyName(static_cast<ImGuiKey>(key)));
        }
        painter draw;
        frame(draw, item, s, binding.capturing ? mix(s.fill, s.accent, .18f) : interaction_fill(item, s));
        const rect inner = item.bounds.inset({s.padding.x, 0.f});
        const float right = std::min(inner.width(), text_width(buffer) + 4.f);
        draw.text({inner.min, {inner.max.x - right, inner.max.y}}, label(name), s.text, align::start);
        draw.text({{inner.max.x - right, inner.min.y}, inner.max}, buffer, binding.capturing ? s.accent : s.muted, align::end);
    }
    return changed;
}

bool multiline(const char* name, std::span<char> buffer, ImVec2 size, ImGuiInputTextFlags flags, const control_style& s) {
    if (buffer.empty()) return false;
    buffer.back() = '\0';
    style scope;
    native_style(scope, s);
    return ImGui::InputTextMultiline(name, buffer.data(), buffer.size(), size, flags);
}

bool multi_combo(const char* name, std::span<const char* const> options, std::span<bool> selected, float width, const control_style& s) {
    const std::size_t count = std::min(options.size(), selected.size());
    const auto chosen = std::count(selected.begin(), selected.begin() + count, true);
    char preview[48]{};
    std::snprintf(preview, sizeof(preview), "%zu selected", static_cast<std::size_t>(chosen));
    style scope;
    native_style(scope, s);
    if (width != 0.f) ImGui::SetNextItemWidth(width);
    bool changed = false;
    if (ImGui::BeginCombo(name, preview)) {
        for (std::size_t i = 0; i < count; ++i) {
            id entry(static_cast<int>(i));
            if (ImGui::Selectable(options[i] ? options[i] : "", selected[i], ImGuiSelectableFlags_NoAutoClosePopups)) {
                selected[i] = !selected[i];
                changed = true;
            }
        }
        ImGui::EndCombo();
    }
    return changed;
}

bool color_picker(const char* name, ImVec4& value, ImGuiColorEditFlags flags, float width) {
    float rgba[4]{value.x, value.y, value.z, value.w};
    if (width != 0.f) ImGui::SetNextItemWidth(width);
    if (!ImGui::ColorPicker4(name, rgba, flags)) return false;
    value = {rgba[0], rgba[1], rgba[2], rgba[3]};
    return true;
}

bool color_edit(const char* name, ImVec4& value, ImGuiColorEditFlags flags, float width) {
    float rgba[4]{value.x, value.y, value.z, value.w};
    if (width != 0.f) ImGui::SetNextItemWidth(width);
    if (!ImGui::ColorEdit4(name, rgba, flags)) return false;
    value = {rgba[0], rgba[1], rgba[2], rgba[3]};
    return true;
}

bool drag(const char* name, float& value, float speed, float min, float max, float width, const char* format, const control_style& s) {
    style scope;
    native_style(scope, s);
    if (width != 0.f) ImGui::SetNextItemWidth(width);
    return ImGui::DragFloat(name, &value, speed, min, max, format);
}

}

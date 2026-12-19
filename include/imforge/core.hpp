#pragma once

#include <imgui.h>
#include <cstdint>

#if IMGUI_VERSION_NUM < 19200
#error Imforge requires Dear ImGui 1.92 or newer.
#endif

namespace imforge {

using color = ImU32;
using texture = ImTextureRef;

constexpr color rgba(unsigned r, unsigned g, unsigned b, unsigned a = 255) noexcept {
    return IM_COL32(r & 255u, g & 255u, b & 255u, a & 255u);
}

color mix(color a, color b, float t) noexcept;
color opacity(color value, float factor) noexcept;

struct rect {
    ImVec2 min{};
    ImVec2 max{};

    static rect from_size(ImVec2 position, ImVec2 size) noexcept;
    float width() const noexcept { return max.x - min.x; }
    float height() const noexcept { return max.y - min.y; }
    ImVec2 size() const noexcept { return {width(), height()}; }
    ImVec2 center() const noexcept { return {(min.x + max.x) * .5f, (min.y + max.y) * .5f}; }
    bool empty() const noexcept { return width() <= 0.f || height() <= 0.f; }
    bool contains(ImVec2 point) const noexcept;
    rect inset(float amount) const noexcept;
    rect inset(ImVec2 amount) const noexcept;
    rect translated(ImVec2 offset) const noexcept;
    rect intersect(rect other) const noexcept;
};

struct corners {
    float top_left{}, top_right{}, bottom_right{}, bottom_left{};
    constexpr corners() = default;
    constexpr corners(float all) : top_left(all), top_right(all), bottom_right(all), bottom_left(all) {}
    constexpr corners(float tl, float tr, float br, float bl)
        : top_left(tl), top_right(tr), bottom_right(br), bottom_left(bl) {}
};

enum class axis { horizontal, vertical };
enum class align { start, center, end, stretch };
enum class justify { start, center, end, between, around, evenly };

ImVec2 resolve_size(ImVec2 requested, ImVec2 preferred) noexcept;
float approach(float value, float target, float rate, float dt) noexcept;

struct animation {
    float value{};
    float update(float target, float rate = 16.f) noexcept;
};

namespace detail {
struct scope {
    scope() = default;
    scope(const scope&) = delete;
    scope& operator=(const scope&) = delete;
};
}

class window : detail::scope {
    bool visible_;
public:
    explicit window(const char* name, bool* open = nullptr, ImGuiWindowFlags flags = 0);
    ~window();
    explicit operator bool() const noexcept { return visible_; }
};

class child : detail::scope {
    bool visible_;
public:
    explicit child(const char* id, ImVec2 size = {}, ImGuiChildFlags flags = 0, ImGuiWindowFlags window_flags = 0);
    ~child();
    explicit operator bool() const noexcept { return visible_; }
};

class popup : detail::scope {
    bool visible_;
public:
    explicit popup(const char* id, ImGuiWindowFlags flags = 0);
    ~popup();
    explicit operator bool() const noexcept { return visible_; }
};

class group : detail::scope {
public:
    group();
    ~group();
};

class id : detail::scope {
public:
    explicit id(const char* value);
    explicit id(int value);
    explicit id(const void* value);
    ~id();
};

class font : detail::scope {
public:
    explicit font(ImFont* value, float size = 0.f);
    ~font();
};

class disabled : detail::scope {
public:
    explicit disabled(bool value = true);
    ~disabled();
};

class clip : detail::scope {
public:
    explicit clip(rect area, bool intersect = true);
    ~clip();
};

class style : detail::scope {
    int colors_{};
    int vars_{};
public:
    style() = default;
    ~style();
    style& set(ImGuiCol index, color value);
    style& set(ImGuiCol index, ImVec4 value);
    style& var(ImGuiStyleVar index, float value);
    style& var(ImGuiStyleVar index, ImVec2 value);
};

enum class easing {
    linear, ease_in, ease_out, ease_in_out,
    sine_in, sine_out, sine_in_out,
    cubic_in, cubic_out, cubic_in_out,
    expo_in, expo_out, expo_in_out,
    back_in, back_out, back_in_out,
    elastic_in, elastic_out, elastic_in_out,
    bounce_in, bounce_out, bounce_in_out,
    hold,
    quad_in_out,
    quart_in, quart_out, quart_in_out,
    quint_in, quint_out, quint_in_out,
    circ_in, circ_out, circ_in_out
};

struct motion_settings {
    float duration = .16f; // seconds, zero disables transitions
    easing curve = easing::cubic_out;
};

enum class palette { graphite, paper, lagoon };

struct theme {
    color background = rgba(15, 16, 19);
    color surface = rgba(24, 26, 31);
    color elevated = rgba(31, 34, 40);
    color border = rgba(47, 51, 58);
    color text = rgba(237, 239, 243);
    color muted = rgba(143, 150, 163);
    color accent = rgba(86, 153, 255);
    float rounding = 6.f;
    ImVec2 padding{10.f, 8.f};
    ImVec2 spacing{8.f, 6.f};

    color success = rgba(56, 190, 142);
    color warning = rgba(242, 176, 73);
    color error = rgba(239, 100, 105);
    float panel_rounding = -1.f;
    float body_size = 0.f; // zero keeps the host font size
    float heading_size = 22.f;
    motion_settings motion{};
    float scale = 1.f;

    static theme preset(palette choice) noexcept;
    theme scaled(float factor) const noexcept;
    void apply(ImGuiStyle& target) const noexcept;
    void apply() const noexcept;
};

}

#pragma once

#include "core.hpp"
#include <span>
#include <string_view>
#include <vector>

namespace imforge {

struct shadow {
    color tint = rgba(0, 0, 0, 0);
    ImVec2 offset{0.f, 3.f};
    float spread = 0.f;
    float softness = 8.f;
};

struct box_style {
    color fill = rgba(24, 26, 31);
    color border = rgba(47, 51, 58);
    corners radius{6.f};
    float border_width = 1.f;
    shadow drop{};
};

struct mesh_vertex {
    ImVec2 position{};
    ImVec2 uv{};
    color tint = rgba(255, 255, 255);
};

// One horizontal run of equal coverage in a rasterized vector shape.
struct coverage_run { unsigned char x, y, length, alpha; };
struct gradient_stop { float position; color tint; };

class painter {
    ImDrawList* list_;
public:
    explicit painter(ImDrawList* list = ImGui::GetWindowDrawList()) noexcept : list_(list) {}
    ImDrawList& native() const noexcept { return *list_; }

    void fill_rect(rect area, color value, corners radius = {}) const;
    void stroke_rect(rect area, color value, corners radius = {}, float thickness = 1.f) const;
    void gradient(rect area, color first, color last, axis direction = axis::vertical, corners radius = {}) const;
    void gradient(rect area, std::span<const gradient_stop> stops, float angle_degrees, corners radius = {}) const;
    void drop_shadow(rect area, shadow value, corners radius = {}) const;
    void box(rect area, const box_style& value) const;
    void arc(ImVec2 center, float radius, float start, float end, color value, float thickness = 1.f, unsigned segments = 0) const;
    bool mesh(std::span<const mesh_vertex> vertices, std::span<const std::uint32_t> indices) const;
    bool mesh(std::span<const mesh_vertex> vertices, std::span<const std::uint32_t> indices, texture image) const;
    bool triangles(std::span<const ImVec2> vertices, std::span<const std::uint32_t> indices, color value) const;
    void line(ImVec2 from, ImVec2 to, color value, float thickness = 1.f) const;
    void circle(ImVec2 center, float radius, color value, bool filled = true, float thickness = 1.f) const;
    void ellipse(ImVec2 center, ImVec2 radius, color value, bool filled = true, float rotation = 0.f, float thickness = 1.f) const;
    void stroke(std::span<const ImVec2> points, color value, bool closed = false, float thickness = 1.f) const;
    void fill(std::span<const ImVec2> points, color value, bool concave = false) const;
    void text(ImVec2 position, std::string_view value, color tint) const;
    void text(rect area, std::string_view value, color tint, align horizontal, align vertical = align::center) const;
    void image(texture value, rect area, ImVec2 uv_min = {}, ImVec2 uv_max = {1.f, 1.f}, color tint = rgba(255, 255, 255), float radius = 0.f) const;
    void coverage(rect area, ImVec2 resolution, std::span<const coverage_run> runs, color tint) const;
    void masked_image(texture value, rect image_area, ImVec2 uv_min, ImVec2 uv_max, rect mask_area,
                      ImVec2 resolution, std::span<const coverage_run> runs) const;
};

class draw_clip : detail::scope {
    ImDrawList* list_;
public:
    explicit draw_clip(const painter& target, rect area, bool intersect = true);
    ~draw_clip();
};

class path {
    std::vector<ImVec2> points_;
    bool closed_{};
public:
    path& reserve(std::size_t count);
    path& clear() noexcept;
    path& move_to(ImVec2 point);
    path& line_to(ImVec2 point);
    path& quadratic_to(ImVec2 control, ImVec2 end, unsigned segments = 0);
    path& cubic_to(ImVec2 first, ImVec2 second, ImVec2 end, unsigned segments = 0);
    path& arc(ImVec2 center, float radius, float start, float end, unsigned segments = 0);
    path& close() noexcept;
    path& translate(ImVec2 offset) noexcept;
    std::span<const ImVec2> points() const noexcept { return points_; }
    void fill(const painter& target, color value, bool concave = false) const;
    void stroke(const painter& target, color value, float thickness = 1.f) const;
};

}

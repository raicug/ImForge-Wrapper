#pragma once

#include "core.hpp"
#include <span>
#include <limits>

namespace imforge {

rect aligned(rect area, ImVec2 size, align horizontal = align::start, align vertical = align::start) noexcept;
rect grid_cell(rect area, unsigned columns, unsigned rows, unsigned column, unsigned row, ImVec2 gap = {}) noexcept;

enum class pin { start, center, end, stretch, scale };
struct axis_bounds { float start, size; };
axis_bounds constrain_axis(float start, float size, float before, float after, pin mode, float minimum = 0.f) noexcept;

struct flex_item {
    float basis{};
    float grow{};
    float shrink{1.f};
    float min{};
    float max{std::numeric_limits<float>::infinity()};
    float cross{-1.f};
};

void flex(rect area, std::span<const flex_item> items, std::span<rect> output, axis direction = axis::horizontal,
          float gap = 0.f, align cross = align::stretch, justify main = justify::start) noexcept;

class region : detail::scope {
    rect bounds_;
    bool clipped_;
public:
    explicit region(const char* name, ImVec2 size, bool clip_content = true);
    ~region();
    rect bounds() const noexcept { return bounds_; }
    rect local() const noexcept { return rect::from_size({}, bounds_.size()); }
    rect screen(rect area) const noexcept { return area.translated(bounds_.min); }
    ImVec2 screen(ImVec2 point) const noexcept { return {bounds_.min.x + point.x, bounds_.min.y + point.y}; }
    void place(ImVec2 point) const;
    void place(rect area) const;
};

}

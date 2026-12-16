#include <imforge/layout.hpp>

#include <algorithm>
#include <cmath>

namespace imforge {

axis_bounds constrain_axis(float start, float size, float before, float after, pin mode, float minimum) noexcept {
    const float delta = after - before;
    switch (mode) {
        case pin::end: return {start + delta, size};
        case pin::center: return {start + delta * .5f, size};
        case pin::stretch: return {start, std::max(minimum, size + delta)};
        case pin::scale:
            if (before > 0.f) return {start * after / before, std::max(minimum, size * after / before)};
            break;
        case pin::start: break;
    }
    return {start, size};
}
namespace {
float nonnegative(float x) noexcept { return std::isfinite(x) ? std::max(0.f, x) : 0.f; }
float offset(float space, align mode) noexcept {
    if (mode == align::center) return space * .5f;
    if (mode == align::end) return space;
    return 0.f;
}

float minimum(const flex_item& item) noexcept { return nonnegative(item.min); }
float maximum(const flex_item& item) noexcept {
    return std::isnan(item.max) ? minimum(item) : std::max(minimum(item), item.max);
}

float basis(const flex_item& item) noexcept { return std::clamp(nonnegative(item.basis), minimum(item), maximum(item)); }
}

rect aligned(rect area, ImVec2 size, align horizontal, align vertical) noexcept {
    const float w = horizontal == align::stretch ? nonnegative(area.width()) : nonnegative(size.x);
    const float h = vertical == align::stretch ? nonnegative(area.height()) : nonnegative(size.y);
    return rect::from_size({area.min.x + offset(area.width() - w, horizontal), area.min.y + offset(area.height() - h, vertical)}, {w, h});
}

rect grid_cell(rect area, unsigned columns, unsigned rows, unsigned column, unsigned row, ImVec2 gap) noexcept {
    if (!columns || !rows || column >= columns || row >= rows) return rect::from_size(area.min, {});
    gap.x = std::min(nonnegative(gap.x), nonnegative(area.width()) / static_cast<float>(std::max(1u, columns - 1u)));
    gap.y = std::min(nonnegative(gap.y), nonnegative(area.height()) / static_cast<float>(std::max(1u, rows - 1u)));
    const float w = nonnegative(area.width() - gap.x * static_cast<float>(columns - 1u)) / static_cast<float>(columns);
    const float h = nonnegative(area.height() - gap.y * static_cast<float>(rows - 1u)) / static_cast<float>(rows);
    return rect::from_size({area.min.x + static_cast<float>(column) * (w + gap.x), area.min.y + static_cast<float>(row) * (h + gap.y)}, {w, h});
}

void flex(rect area, std::span<const flex_item> items, std::span<rect> output, axis direction, float gap, align cross, justify main) noexcept {
    const std::size_t count = std::min(items.size(), output.size());
    if (!count) return;
    const bool row = direction == axis::horizontal;
    const float length = nonnegative(row ? area.width() : area.height());
    const float cross_length = nonnegative(row ? area.height() : area.width());
    gap = nonnegative(gap);
    const float available = std::max(0.f, length - gap * static_cast<float>(count - 1));
    float remaining = available;

    for (std::size_t i = 0; i < count; ++i) {
        output[i] = rect::from_size({}, {basis(items[i]), 0.f});
        remaining -= output[i].max.x;
    }

    for (std::size_t pass = 0; pass <= count && std::abs(remaining) > .001f; ++pass) {
        const bool grow = remaining > 0.f;
        const auto weight = [&](std::size_t i) {
            const float size = output[i].max.x;
            return grow ? (size < maximum(items[i]) ? nonnegative(items[i].grow) : 0.f)
                        : (size > minimum(items[i]) ? nonnegative(items[i].shrink) * basis(items[i]) : 0.f);
        };
        float weights = 0.f;
        for (std::size_t i = 0; i < count; ++i) weights += weight(i);
        if (weights <= 0.f || !std::isfinite(weights)) break;
        float used = 0.f;
        for (std::size_t i = 0; i < count; ++i) {
            const float old = output[i].max.x;
            const float next = std::clamp(old + remaining * weight(i) / weights, minimum(items[i]), maximum(items[i]));
            output[i].max.x = next;
            used += next - old;
        }
        remaining -= used;
        if (std::abs(used) < .001f) break;
    }

    float start = 0.f;
    const float free = std::max(0.f, remaining);
    switch (main) {
    case justify::center: start = free * .5f; break;
    case justify::end: start = free; break;
    case justify::between: if (count > 1) gap += free / static_cast<float>(count - 1); break;
    case justify::around: {
        const float extra = free / static_cast<float>(count);
        start = extra * .5f;
        gap += extra;
        break;
    }
    case justify::evenly: start = free / static_cast<float>(count + 1); gap += start; break;
    default: break;
    }

    for (std::size_t i = 0; i < count; ++i) {
        const float size = output[i].max.x;
        const float other = cross == align::stretch || items[i].cross < 0.f ? cross_length : nonnegative(items[i].cross);
        const float shift = offset(cross_length - other, cross);
        const ImVec2 position = row ? ImVec2{area.min.x + start, area.min.y + shift} : ImVec2{area.min.x + shift, area.min.y + start};
        output[i] = rect::from_size(position, row ? ImVec2{size, other} : ImVec2{other, size});
        start += size + gap;
    }
}

region::region(const char* name, ImVec2 size, bool clip_content)
    : bounds_(rect::from_size(ImGui::GetCursorScreenPos(), resolve_size(size, ImGui::GetContentRegionAvail()))), clipped_(clip_content) {
    ImGui::BeginGroup();
    ImGui::PushID(name);
    if (clipped_) ImGui::PushClipRect(bounds_.min, bounds_.max, true);
}

region::~region() {
    if (clipped_) ImGui::PopClipRect();
    ImGui::SetCursorScreenPos(bounds_.min);
    ImGui::Dummy(bounds_.size());
    ImGui::PopID();
    ImGui::EndGroup();
}

void region::place(ImVec2 point) const { ImGui::SetCursorScreenPos(screen(point)); }
void region::place(rect area) const { place(area.min); }

}

#include <imforge/draw.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <numbers>

namespace imforge {
namespace {
constexpr float pi = std::numbers::pi_v<float>;

bool visible(color value) noexcept { return (value & IM_COL32_A_MASK) != 0; }
color tint(color value) noexcept { return ImGui::GetColorU32(value); }

float distance(ImVec2 a, ImVec2 b) noexcept { return std::hypot(a.x - b.x, a.y - b.y); }
bool finite(ImVec2 p) noexcept { return std::isfinite(p.x) && std::isfinite(p.y); }

float safe_radius(float r) noexcept { return std::isfinite(r) ? std::max(0.f, r) : 0.f; }

struct outline {
    std::array<ImVec2, 68> points{};
    int count{};

    void push(ImVec2 p) noexcept {
        if (count && distance(points[static_cast<std::size_t>(count - 1)], p) < .0001f) return;
        if (count < static_cast<int>(points.size())) points[static_cast<std::size_t>(count++)] = p;
    }

    void arc(ImVec2 center, float radius, float angle) noexcept {
        if (radius <= .001f) {
            push(center);
            return;
        }
        const int segments = std::clamp(static_cast<int>(std::ceil(std::sqrt(std::min(radius, 256.f)) * 1.5f)), 4, 16);
        for (int i = 0; i <= segments; ++i) {
            const float a = angle + pi * .5f * static_cast<float>(i) / static_cast<float>(segments);
            push({center.x + std::cos(a) * radius, center.y + std::sin(a) * radius});
        }
    }
};

outline rounded(rect area, corners r) noexcept {
    outline out;
    if (area.empty() || !finite(area.min) || !finite(area.max)) return out;
    r = {safe_radius(r.top_left), safe_radius(r.top_right), safe_radius(r.bottom_right), safe_radius(r.bottom_left)};
    float scale = 1.f;
    const auto fit = [&](float sum, float length) { if (sum > length) scale = std::min(scale, length / sum); };
    fit(r.top_left + r.top_right, area.width());
    fit(r.bottom_left + r.bottom_right, area.width());
    fit(r.top_left + r.bottom_left, area.height());
    fit(r.top_right + r.bottom_right, area.height());
    r = {r.top_left * scale, r.top_right * scale, r.bottom_right * scale, r.bottom_left * scale};

    out.arc({area.min.x + r.top_left, area.min.y + r.top_left}, r.top_left, pi);
    out.arc({area.max.x - r.top_right, area.min.y + r.top_right}, r.top_right, pi * 1.5f);
    out.arc({area.max.x - r.bottom_right, area.max.y - r.bottom_right}, r.bottom_right, 0.f);
    out.arc({area.min.x + r.bottom_left, area.max.y - r.bottom_left}, r.bottom_left, pi * .5f);
    if (out.count > 1 && distance(out.points[0], out.points[static_cast<std::size_t>(out.count - 1)]) < .0001f) --out.count;
    return out;
}

void polyline(ImDrawList& list, const ImVec2* points, int count, color value, ImDrawFlags flags, float thickness) {
#if IMGUI_VERSION_NUM >= 19280
    list.AddPolyline(points, count, value, thickness, flags);
#else
    list.AddPolyline(points, count, value, flags, thickness);
#endif
}

float align_offset(float space, align mode) noexcept {
    if (mode == align::center) return std::max(0.f, space) * .5f;
    if (mode == align::end) return std::max(0.f, space);
    return 0.f;
}

unsigned curve_segments(float length, unsigned requested) noexcept {
    if (requested) return std::clamp(requested, 1u, 128u);
    return static_cast<unsigned>(std::clamp(std::ceil(std::sqrt(std::max(0.f, std::min(length, 16384.f))) * 1.6f), 6.f, 96.f));
}

bool fits(const ImDrawList& list, std::size_t count) noexcept {
    const auto available = static_cast<std::size_t>(std::numeric_limits<int>::max() - std::max(list.VtxBuffer.Size, list.IdxBuffer.Size));
    if (count > available) return false;
    if constexpr (sizeof(ImDrawIdx) == 2) {
        if (!(list.Flags & ImDrawListFlags_AllowVtxOffset) && static_cast<std::size_t>(list.VtxBuffer.Size) + count > 65535u) return false;
    }
    return true;
}

bool emit_mesh(ImDrawList& list, std::span<const mesh_vertex> vertices, std::span<const std::uint32_t> indices, const texture* image) {
    if (indices.size() % 3 != 0 || !fits(list, indices.size())) return false;
    for (const auto& vertex : vertices) if (!finite(vertex.position) || (image && !finite(vertex.uv))) return false;
    for (const auto index : indices) if (index >= vertices.size()) return false;
    if (indices.empty()) return true;

    if (image) list.PushTexture(*image);
    const ImVec2 white = ImGui::GetFontTexUvWhitePixel();
    for (std::size_t i = 0; i < indices.size(); i += 3) {
        list.PrimReserve(3, 3);
        for (std::size_t j = i; j < i + 3; ++j) {
            const auto& v = vertices[indices[j]];
            list.PrimVtx(v.position, image ? v.uv : white, tint(v.tint));
        }
    }
    if (image) list.PopTexture();
    return true;
}

corners expand(corners r, float amount) noexcept {
    return {r.top_left + amount, r.top_right + amount, r.bottom_right + amount, r.bottom_left + amount};
}
}

void painter::fill_rect(rect area, color value, corners radius) const {
    if (!visible(value)) return;
    if (area.empty() || !finite(area.min) || !finite(area.max)) return;
    if (radius.top_left == radius.top_right && radius.top_left == radius.bottom_right && radius.top_left == radius.bottom_left) {
        list_->AddRectFilled(area.min, area.max, tint(value), safe_radius(radius.top_left));
        return;
    }
    const auto shape = rounded(area, radius);
    if (shape.count >= 3) list_->AddConvexPolyFilled(shape.points.data(), shape.count, tint(value));
}

void painter::stroke_rect(rect area, color value, corners radius, float thickness) const {
    if (!visible(value) || thickness <= 0.f) return;
    const auto shape = rounded(area, radius);
    if (shape.count >= 3) polyline(*list_, shape.points.data(), shape.count, tint(value), ImDrawFlags_Closed, thickness);
}

void painter::gradient(rect area, color first, color last, axis direction, corners radius) const {
    const auto shape = rounded(area, radius);
    if (shape.count < 3 || (!visible(first) && !visible(last))) return;
    const int start = list_->VtxBuffer.Size;
    list_->AddConvexPolyFilled(shape.points.data(), shape.count, rgba(255, 255, 255));
    const bool horizontal = direction == axis::horizontal;
    const float origin = horizontal ? area.min.x : area.min.y;
    const float length = horizontal ? area.width() : area.height();
    const float alpha = ImGui::GetStyle().Alpha;
    for (int i = start; i < list_->VtxBuffer.Size; ++i) {
        auto& vertex = list_->VtxBuffer[i];
        const float component = horizontal ? vertex.pos.x : vertex.pos.y;
        const float coverage = static_cast<float>((vertex.col >> IM_COL32_A_SHIFT) & 255u) / 255.f;
        vertex.col = opacity(mix(first, last, (component - origin) / length), coverage * alpha);
    }
}

void painter::gradient(rect area, std::span<const gradient_stop> stops, float angle_degrees, corners radius) const {
    const auto shape = rounded(area, radius);
    if (shape.count < 3 || stops.empty() || !std::isfinite(angle_degrees)) return;
    if (stops.size() == 1) { fill_rect(area, stops.front().tint, radius); return; }

    std::vector<gradient_stop> ordered(stops.begin(), stops.end());
    for (auto& stop : ordered) stop.position = std::isfinite(stop.position) ? std::clamp(stop.position, 0.f, 1.f) : 0.f;
    std::stable_sort(ordered.begin(), ordered.end(), [](const auto& a, const auto& b) { return a.position < b.position; });
    ordered.insert(ordered.begin(), {0.f, ordered.front().tint});
    ordered.push_back({1.f, ordered.back().tint});
    const float angle = std::remainder(angle_degrees, 360.f) * pi / 180.f;
    const ImVec2 direction{std::sin(angle), -std::cos(angle)};
    const float length = std::abs(area.width() * direction.x) + std::abs(area.height() * direction.y);
    const auto center = area.center();
    const auto project = [&](ImVec2 p) { return ((p.x - center.x) * direction.x + (p.y - center.y) * direction.y) / length + .5f; };

    const auto cut = [&](std::span<const ImVec2> input, float edge, float side) {
        std::vector<ImVec2> output;
        output.reserve(input.size() + 2);
        for (std::size_t i = 0; i < input.size(); ++i) {
            const auto a = input[i], b = input[(i + 1) % input.size()];
            const float da = (project(a) - edge) * side, db = (project(b) - edge) * side;
            if (da >= 0.f) output.push_back(a);
            if (da * db < 0.f) {
                const float t = da / (da - db);
                output.push_back({a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t});
            }
        }
        return output;
    };
    const std::span points(shape.points.data(), static_cast<std::size_t>(shape.count));
    for (std::size_t i = 0; i + 1 < ordered.size(); ++i) {
        const auto first = ordered[i], last = ordered[i + 1];
        if (last.position <= first.position) continue;
        const auto low = cut(points, first.position, 1.f);
        const auto band = cut(low, last.position, -1.f);
        if (band.size() < 3) continue;
        std::vector<mesh_vertex> vertices;
        std::vector<std::uint32_t> indices;
        for (const auto point : band) vertices.push_back({point, {}, mix(first.tint, last.tint, (project(point) - first.position) / (last.position - first.position))});
        for (std::uint32_t j = 1; j + 1u < static_cast<std::uint32_t>(band.size()); ++j) indices.insert(indices.end(), {0u, j, j + 1u});
        mesh(vertices, indices);
    }
}

void painter::drop_shadow(rect area, shadow value, corners radius) const {
    if (!visible(value.tint) || area.empty()) return;
    const float softness = std::clamp(safe_radius(value.softness), 0.f, 64.f);
    const float spread = std::isfinite(value.spread) ? std::clamp(value.spread, -64.f, 64.f) : 0.f;
    const int layers = std::clamp(static_cast<int>(std::ceil(softness / 2.f)), 1, 12);
    const float a = static_cast<float>((value.tint >> IM_COL32_A_SHIFT) & 255u) / 255.f;
    const float per_layer = a > 0.f ? (1.f - std::pow(1.f - a, 1.f / static_cast<float>(layers))) / a : 0.f;
    const rect base = area.translated(value.offset);
    for (int i = layers; i >= 1; --i) {
        const float offset = spread + softness * static_cast<float>(i) / static_cast<float>(layers);
        fill_rect(base.inset(-offset), opacity(value.tint, per_layer), expand(radius, offset));
    }
}

void painter::box(rect area, const box_style& value) const {
    drop_shadow(area, value.drop, value.radius);
    fill_rect(area, value.fill, value.radius);
    if (value.border_width > 0.f) {
        const float half = value.border_width * .5f;
        stroke_rect(area.inset(half), value.border, expand(value.radius, -half), value.border_width);
    }
}

void painter::arc(ImVec2 center, float radius, float start, float end, color value, float thickness, unsigned segments) const {
    if (!finite(center) || !std::isfinite(radius) || radius <= 0.f || !std::isfinite(start) || !std::isfinite(end) || !std::isfinite(end - start)) return;
    segments = curve_segments(radius * std::abs(end - start), segments);
    std::array<ImVec2, 129> points{};
    for (unsigned i = 0; i <= segments; ++i) {
        const float a = start + (end - start) * static_cast<float>(i) / static_cast<float>(segments);
        points[i] = {center.x + std::cos(a) * radius, center.y + std::sin(a) * radius};
    }
    stroke(std::span(points.data(), segments + 1u), value, false, thickness);
}

bool painter::mesh(std::span<const mesh_vertex> vertices, std::span<const std::uint32_t> indices) const {
    return emit_mesh(*list_, vertices, indices, nullptr);
}

bool painter::mesh(std::span<const mesh_vertex> vertices, std::span<const std::uint32_t> indices, texture image) const {
    return emit_mesh(*list_, vertices, indices, &image);
}

bool painter::triangles(std::span<const ImVec2> vertices, std::span<const std::uint32_t> indices, color value) const {
    if (indices.size() % 3 != 0 || !fits(*list_, indices.size()) || !std::all_of(vertices.begin(), vertices.end(), finite)) return false;
    if (std::any_of(indices.begin(), indices.end(), [&](std::uint32_t i) { return i >= vertices.size(); })) return false;
    if (!visible(value)) return true;
    const auto saved = list_->Flags;
    list_->Flags &= ~ImDrawListFlags_AntiAliasedFill;
    const color ink = tint(value);
    for (std::size_t i = 0; i < indices.size(); i += 3)
        list_->AddTriangleFilled(vertices[indices[i]], vertices[indices[i + 1]], vertices[indices[i + 2]], ink);
    list_->Flags = saved;
    return true;
}

void painter::line(ImVec2 from, ImVec2 to, color value, float thickness) const {
    if (visible(value) && thickness > 0.f && finite(from) && finite(to)) list_->AddLine(from, to, tint(value), thickness);
}

void painter::circle(ImVec2 center, float radius, color value, bool filled, float thickness) const {
    if (!visible(value) || !finite(center) || !std::isfinite(radius) || radius <= 0.f) return;
    if (filled) list_->AddCircleFilled(center, radius, tint(value));
    else if (thickness > 0.f) list_->AddCircle(center, radius, tint(value), 0, thickness);
}

void painter::ellipse(ImVec2 center, ImVec2 radius, color value, bool filled, float rotation, float thickness) const {
    if (!visible(value) || !finite(center) || !finite(radius) || radius.x <= 0.f || radius.y <= 0.f || !std::isfinite(rotation)) return;
    if (filled) list_->AddEllipseFilled(center, radius, tint(value), rotation);
    else if (thickness > 0.f) list_->AddEllipse(center, radius, tint(value), rotation, 0, thickness);
}

void painter::stroke(std::span<const ImVec2> points, color value, bool closed, float thickness) const {
    if (!visible(value) || thickness <= 0.f || points.size() < 2 || points.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())) return;
    if (!std::all_of(points.begin(), points.end(), finite)) return;
    polyline(*list_, points.data(), static_cast<int>(points.size()), tint(value), closed ? ImDrawFlags_Closed : ImDrawFlags_None, thickness);
}

void painter::fill(std::span<const ImVec2> points, color value, bool concave) const {
    if (!visible(value) || points.size() < 3 || points.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())) return;
    if (!std::all_of(points.begin(), points.end(), finite)) return;
    if (distance(points.front(), points.back()) < .0001f) points = points.first(points.size() - 1);
    if (points.size() < 3) return;
    double area = 0;
    for (std::size_t i = 0, j = points.size() - 1; i < points.size(); j = i++) {
        area += static_cast<double>(points[j].x) * points[i].y - static_cast<double>(points[i].x) * points[j].y;
    }
    if (std::abs(area) < .0001) return;
    const auto draw = [&](const ImVec2* data) {
        if (concave) list_->AddConcavePolyFilled(data, static_cast<int>(points.size()), tint(value));
        else list_->AddConvexPolyFilled(data, static_cast<int>(points.size()), tint(value));
    };
    if (area > 0) draw(points.data());
    else {
        std::vector<ImVec2> reversed(points.rbegin(), points.rend());
        draw(reversed.data());
    }
}

void painter::text(ImVec2 position, std::string_view value, color ink) const {
    if (!value.empty() && visible(ink) && finite(position)) list_->AddText(position, tint(ink), value.data(), value.data() + value.size());
}

void painter::text(rect area, std::string_view value, color ink, align horizontal, align vertical) const {
    if (area.empty() || value.empty() || !visible(ink)) return;
    const ImVec2 size = ImGui::CalcTextSize(value.data(), value.data() + value.size());
    const ImVec2 position{area.min.x + align_offset(area.width() - size.x, horizontal), area.min.y + align_offset(area.height() - size.y, vertical)};
    const ImVec4 bounds{area.min.x, area.min.y, area.max.x, area.max.y};
    list_->AddText(ImGui::GetFont(), ImGui::GetFontSize(), position, tint(ink), value.data(), value.data() + value.size(), 0.f, &bounds);
}

void painter::image(texture value, rect area, ImVec2 uv_min, ImVec2 uv_max, color ink, float radius) const {
    if (area.empty() || !visible(ink)) return;
    if (radius > 0.f) list_->AddImageRounded(value, area.min, area.max, uv_min, uv_max, tint(ink), radius);
    else list_->AddImage(value, area.min, area.max, uv_min, uv_max, tint(ink));
}

namespace {
template<typename Draw>
void draw_coverage(rect area, ImVec2 resolution, std::span<const coverage_run> runs, Draw draw) {
    if (area.empty() || resolution.x <= 0.f || resolution.y <= 0.f) return;
    const float sx = area.width() / resolution.x;
    const float sy = area.height() / resolution.y;
    for (const auto& run : runs) {
        if (!run.alpha || !run.length || run.x >= resolution.x || run.y >= resolution.y) continue;
        const rect row{{area.min.x + run.x * sx, area.min.y + run.y * sy},
                       {area.min.x + std::min(static_cast<float>(run.x + run.length), resolution.x) * sx,
                        area.min.y + (run.y + 1.f) * sy}};
        draw(row, run.alpha);
    }
}
}

void painter::coverage(rect area, ImVec2 resolution, std::span<const coverage_run> runs, color ink) const {
    const auto alpha = (ink >> IM_COL32_A_SHIFT) & 0xffu;
    draw_coverage(area, resolution, runs, [&](rect row, unsigned opacity) {
        fill_rect(row, (ink & ~IM_COL32_A_MASK) | ((alpha * opacity / 255u) << IM_COL32_A_SHIFT));
    });
}

void painter::masked_image(texture value, rect image_area, ImVec2 uv_min, ImVec2 uv_max, rect mask_area,
                           ImVec2 resolution, std::span<const coverage_run> runs) const {
    if (image_area.empty()) return;
    const auto uv = [&](ImVec2 point) {
        return ImVec2{uv_min.x + (point.x - image_area.min.x) / image_area.width() * (uv_max.x - uv_min.x),
                      uv_min.y + (point.y - image_area.min.y) / image_area.height() * (uv_max.y - uv_min.y)};
    };
    draw_coverage(mask_area, resolution, runs, [&](rect row, unsigned alpha) {
        row.min = {std::max(row.min.x, image_area.min.x), std::max(row.min.y, image_area.min.y)};
        row.max = {std::min(row.max.x, image_area.max.x), std::min(row.max.y, image_area.max.y)};
        image(value, row, uv(row.min), uv(row.max), IM_COL32(255, 255, 255, alpha));
    });
}

draw_clip::draw_clip(const painter& target, rect area, bool intersect) : list_(&target.native()) {
    list_->PushClipRect(area.min, area.max, intersect);
}

draw_clip::~draw_clip() { list_->PopClipRect(); }

path& path::reserve(std::size_t count) { points_.reserve(count); return *this; }
path& path::clear() noexcept { points_.clear(); closed_ = false; return *this; }
path& path::move_to(ImVec2 point) { clear(); return line_to(point); }

path& path::line_to(ImVec2 point) {
    if (finite(point) && (points_.empty() || distance(points_.back(), point) > .0001f)) points_.push_back(point);
    return *this;
}

path& path::quadratic_to(ImVec2 control, ImVec2 end, unsigned segments) {
    if (points_.empty()) return line_to(end);
    if (!finite(control) || !finite(end)) return *this;
    const ImVec2 start = points_.back();
    segments = curve_segments(distance(start, control) + distance(control, end), segments);
    for (unsigned i = 1; i <= segments; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(segments);
        const float u = 1.f - t;
        line_to({u * u * start.x + 2.f * u * t * control.x + t * t * end.x,
                 u * u * start.y + 2.f * u * t * control.y + t * t * end.y});
    }
    return *this;
}

path& path::cubic_to(ImVec2 first, ImVec2 second, ImVec2 end, unsigned segments) {
    if (points_.empty()) return line_to(end);
    if (!finite(first) || !finite(second) || !finite(end)) return *this;
    const ImVec2 start = points_.back();
    segments = curve_segments(distance(start, first) + distance(first, second) + distance(second, end), segments);
    for (unsigned i = 1; i <= segments; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(segments);
        const float u = 1.f - t;
        const float a = u * u * u, b = 3.f * u * u * t, c = 3.f * u * t * t, d = t * t * t;
        line_to({a * start.x + b * first.x + c * second.x + d * end.x,
                 a * start.y + b * first.y + c * second.y + d * end.y});
    }
    return *this;
}

path& path::arc(ImVec2 center, float radius, float start, float end, unsigned segments) {
    if (!finite(center) || !std::isfinite(radius) || radius <= 0.f || !std::isfinite(start) || !std::isfinite(end)) return *this;
    segments = curve_segments(radius * std::abs(end - start), segments);
    for (unsigned i = 0; i <= segments; ++i) {
        const float a = start + (end - start) * static_cast<float>(i) / static_cast<float>(segments);
        line_to({center.x + std::cos(a) * radius, center.y + std::sin(a) * radius});
    }
    return *this;
}

path& path::close() noexcept {
    if (points_.size() > 1 && distance(points_.front(), points_.back()) < .0001f) points_.pop_back();
    closed_ = true;
    return *this;
}

path& path::translate(ImVec2 offset) noexcept {
    if (finite(offset)) for (auto& point : points_) { point.x += offset.x; point.y += offset.y; }
    return *this;
}

void path::fill(const painter& target, color value, bool concave) const { target.fill(points_, value, concave); }
void path::stroke(const painter& target, color value, float thickness) const { target.stroke(points_, value, closed_, thickness); }

}

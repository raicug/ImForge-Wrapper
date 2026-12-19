#include <imforge/components.hpp>
#include <cmath>

namespace imforge {

int grid_columns(float available, float minimum, float gap, int count) noexcept {
    if (count <= 0) return 0;
    gap = std::max(0.f, gap);
    const float fit = (std::max(0.f, available) + gap) / (std::max(1.f, minimum) + gap);
    return static_cast<int>(std::min(std::max(1.f, fit), static_cast<float>(std::min(count, 64))));
}

void heading(const char* text, const theme& t) {
    font title(nullptr, t.heading_size);
    ImGui::TextUnformatted(text);
}

void tooltip(const char* text, float delay) {
    if (!ImGui::IsItemHovered()) return;
    id owner(static_cast<int>(ImGui::GetItemID()));
    auto* storage = ImGui::GetStateStorage();
    const auto frame = ImGui::GetID("tooltip.frame"), start = ImGui::GetID("tooltip.start");
    const float now = static_cast<float>(ImGui::GetTime());
    if (storage->GetInt(frame, -2) != ImGui::GetFrameCount() - 1) storage->SetFloat(start, now);
    storage->SetInt(frame, ImGui::GetFrameCount());
    if (now - storage->GetFloat(start) >= delay) ImGui::SetTooltip("%s", text);
}

void skeleton(ImVec2 size, const theme& t) {
    ImGui::Dummy(resolve_size(size, {ImGui::CalcItemWidth(), ImGui::GetFrameHeight()}));
    if (!ImGui::IsItemVisible()) return;
    const float pulse = t.motion.duration > 0.f ? .5f + .45f * std::sin(static_cast<float>(ImGui::GetTime()) * 4.f) : .5f;
    painter{}.fill_rect({ImGui::GetItemRectMin(), ImGui::GetItemRectMax()}, mix(t.surface, t.border, pulse), t.rounding);
}

int graph(const char* name, std::span<const float> samples, int& selected, ImVec2 size, const theme& t) {
    const auto item = interact(name, resolve_size(size, {ImGui::CalcItemWidth(), 140.f}));
    if (!item.visible || samples.empty()) return -1;
    const auto [lo, hi] = std::minmax_element(samples.begin(), samples.end());
    const int last = static_cast<int>(samples.size() - 1);
    const auto area = item.bounds.inset(std::min({t.padding.x, item.bounds.width() * .25f, item.bounds.height() * .25f}));
    const auto point = [&](int i) {
        const float x = last ? static_cast<float>(i) / static_cast<float>(last) : .5f;
        const float y = *hi > *lo ? static_cast<float>((double(samples[i]) - *lo) / (double(*hi) - *lo)) : .5f;
        return ImVec2{area.min.x + area.width() * x, area.max.y - area.height() * y};
    };
    painter p;
    p.fill_rect(item.bounds, t.surface, t.rounding);
    if (item.focused) p.stroke_rect(item.bounds, t.accent, t.rounding);
    for (int i = 1; i <= last; ++i) p.line(point(i - 1), point(i), t.accent, 2.f);
    if (!last) p.circle(point(0), 3.f, t.accent);
    if (item.focused) {
        if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow)) selected = std::max(0, std::clamp(selected, 0, last) - 1);
        if (ImGui::IsKeyPressed(ImGuiKey_RightArrow)) selected = std::min(last, std::max(-1, selected) + 1);
    }
    int hovered = -1;
    if (item.hovered) {
        const float x = std::clamp((ImGui::GetMousePos().x - area.min.x) / area.width(), 0.f, 1.f);
        hovered = static_cast<int>(std::round(x * static_cast<float>(last)));
        p.circle(point(hovered), 4.f, t.text);
        ImGui::SetTooltip("%d   %.3f", hovered, samples[hovered]);
        if (item.pressed) selected = hovered;
    }
    if (selected >= 0 && selected <= last) p.circle(point(selected), 6.f, t.accent, false, 2.f);
    return hovered;
}

void notifications::push(std::string_view message, color marker, float seconds) {
    if (!(seconds > 0.f)) return;
    if (items_.size() == 5) items_.erase(items_.begin());
    items_.push_back({std::string(message), ImGui::GetTime() + seconds, marker});
}

void notifications::draw(const theme& t) {
    const double now = ImGui::GetTime();
    std::erase_if(items_, [now](const entry& item) { return item.expires <= now; });
    auto* view = ImGui::GetMainViewport();
    painter p(ImGui::GetForegroundDrawList());
    float y = view->WorkPos.y + view->WorkSize.y - t.padding.y * 2.f;
    const float right = view->WorkPos.x + view->WorkSize.x - t.padding.x * 2.f;
    for (const auto& item : items_) {
        const auto size = ImGui::CalcTextSize(item.message.c_str());
        const float fade = t.motion.duration > 0.f ? std::min(1.f, float(item.expires - now) / t.motion.duration) : 1.f;
        const rect box{{right - size.x - t.padding.x * 3.f, y - size.y - t.padding.y * 2.f}, {right, y}};
        p.fill_rect(box, opacity(t.elevated, fade), t.rounding);
        p.circle({box.min.x + t.padding.x, box.center().y}, 3.f, opacity(item.marker, fade));
        p.text({box.min.x + t.padding.x * 2.f, box.min.y + t.padding.y}, item.message, opacity(t.text, fade));
        y = box.min.y - t.spacing.y;
    }
}

}

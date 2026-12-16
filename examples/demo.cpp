#include "demo.hpp"
#include <imforge/imforge.hpp>
#include <array>

void draw_demo() {
    using namespace imforge;

    static int page = 0, quality = 1;
    static bool enabled = true, shadows = false, grid = true;
    static float exposure = 1.2f, detail = .65f, low = .2f, high = .8f;
    static int samples = 16;
    static ImVec4 accent{.34f, .6f, 1.f, 1.f};
    static std::array<char, 64> name{"Studio"};
    static tween indicator{1.f};

    const ImVec2 display = ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowPos({}, ImGuiCond_Always);
    ImGui::SetNextWindowSize(display, ImGuiCond_Always);
    style chrome;
    chrome.var(ImGuiStyleVar_WindowPadding, ImVec2{20, 20}).var(ImGuiStyleVar_WindowRounding, 0.f);
    window app("Imforge", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);
    if (!app) return;

    theme t;
    t.accent = ImGui::ColorConvertFloat4ToU32(accent);
    auto controls = control_style::from(t);
    const float width = ImGui::GetContentRegionAvail().x;
    {
        region heading("header", {width, 84.f});
        painter p;
        const auto b = heading.bounds();
        p.gradient(b, rgba(30, 35, 45), rgba(18, 19, 24), axis::horizontal, 12.f);
        p.stroke_rect(b.inset(.5f), t.border, 12.f);
        p.fill_rect(rect::from_size(heading.screen(ImVec2{18, 20}), {5, 44}), t.accent, 3.f);
        {
            font title(nullptr, 23.f);
            p.text(heading.screen(ImVec2{36, 17}), "Imforge", t.text);
        }
        p.text(heading.screen(ImVec2{36, 47}), "C++20 / Dear ImGui", t.muted);
        indicator.to(enabled ? 1.f : 0.f, .22f, easing::ease_out);
        const float a = indicator.update();
        p.circle(heading.screen(ImVec2{width - 28.f, 42.f}), 4.f + 2.f * a, mix(t.muted, t.accent, a));
    }

    const char* pages[]{"Render", "Layout", "Appearance"};
    segmented("pages", pages, page, {width, 34.f}, controls);
    const float gap = 12.f;
    const float card_width = (width - gap) * .5f;
    if (page == 0) {
        {
            child settings("render", {card_width, 0}, ImGuiChildFlags_Borders);
            if (settings) {
                ImGui::TextUnformatted("Display settings");
                ImGui::Separator();
                toggle("Renderer enabled", enabled, {-1, 32}, controls);
                toggle("Soft shadows", shadows, {-1, 32}, controls);
                slider("Exposure", exposure, 0.f, 2.f, {-1, 46}, "%.2f", controls);
                slider("Samples", samples, 1, 64, {-1, 46}, "%d", controls);
                range_slider("Luminance", low, high, 0.f, 1.f, {-1, 48}, controls);
                const char* qualities[]{"Low", "High", "Ultra"};
                ImGui::SetNextItemWidth(-1);
                combo("##quality", qualities, quality, -1, controls);
                knob("Detail", detail, 0.f, 1.f, {92, 105}, "%.2f", controls);
                progress(detail, {-1, 20}, "Render progress", controls);
            }
        }
        ImGui::SameLine(0, gap);
        {
            child preview("preview", {0, 0}, ImGuiChildFlags_Borders);
            if (preview) {
                ImGui::TextUnformatted("Custom drawing");
                ImGui::Separator();
                const float avail = ImGui::GetContentRegionAvail().x;
                region panel("chart", {avail, 240});
                painter p;
                const rect bounds = panel.bounds();
                p.box(bounds, {rgba(20, 23, 29), t.border, 12.f, 1.f, {}});
                const rect chart = bounds.inset({20, 24});
                for (int i = 0; i < 6; ++i) {
                    const float y = chart.min.y + chart.height() * static_cast<float>(i) / 5.f;
                    p.line({chart.min.x, y}, {chart.max.x, y}, opacity(t.muted, .15f));
                }
                path curve;
                curve.move_to({chart.min.x, chart.max.y - 18.f})
                     .cubic_to({chart.min.x + chart.width() * .35f, chart.min.y + 45.f},
                               {chart.min.x + chart.width() * .7f, chart.max.y - 80.f},
                               {chart.max.x, chart.min.y + 12.f});
                curve.stroke(p, t.accent, 2.5f);
                p.circle({chart.max.x, chart.min.y + 12.f}, 4.f, t.accent);
            }
        }
    } else if (page == 1) {
        toggle("Show grid", grid, {-1, 32}, controls);
        region area("layout", {width, 260});
        painter p;
        const auto b = area.bounds();
        p.fill_rect(b, t.surface, 8.f);
        const std::array<flex_item, 3> items{{{68, 1, 1, 48}, {68, 2, 1, 48}, {68, 1, 1, 48}}};
        std::array<rect, 3> cells{};
        flex(b.inset(16.f), items, cells, axis::horizontal, 10.f, align::stretch);
        for (std::size_t i = 0; i < cells.size(); ++i) {
            p.gradient(cells[i], mix(t.surface, t.accent, .16f), t.background, axis::vertical, 8.f);
            if (grid) p.stroke_rect(cells[i], t.border, 8.f);
            p.text(cells[i], i == 1 ? "2x" : "1x", t.text, align::center);
        }
    } else {
        input("Project", name, "Name", 240.f, 0, controls);
        color_edit("Accent", accent, ImGuiColorEditFlags_NoInputs);
        if (button("Reset style", {140, 32}, controls)) accent = {.34f, .6f, 1.f, 1.f};
    }
}

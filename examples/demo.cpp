#include "demo.hpp"
#include <imforge/imforge.hpp>
#include <array>

void draw_demo(bool start_on_motion) {
    using namespace imforge;

    static int page = start_on_motion ? 3 : 0, quality = 1;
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

    const char* pages[]{"Render", "Layout", "Appearance", "Motion"};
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
    } else if (page == 2) {
        input("Project", name, "Name", 240.f, 0, controls);
        color_edit("Accent", accent, ImGuiColorEditFlags_NoInputs);
        if (button("Reset style", {140, 32}, controls)) accent = {.34f, .6f, 1.f, 1.f};
    } else {
        struct preset { const char* name; easing curve; };
        constexpr std::array presets{preset{"Linear", easing::linear}, preset{"Sine", easing::sine_in_out},
            preset{"Quadratic", easing::quad_in_out}, preset{"Cubic", easing::cubic_in_out},
            preset{"Quartic", easing::quart_in_out}, preset{"Quintic", easing::quint_in_out},
            preset{"Circular", easing::circ_in_out}, preset{"Exponential", easing::expo_out},
            preset{"Back", easing::back_out}, preset{"Elastic", easing::elastic_out},
            preset{"Bounce", easing::bounce_out}, preset{"Hold", easing::hold}};
        std::array<const char*, presets.size()> labels{};
        for (std::size_t i = 0; i < labels.size(); ++i) labels[i] = presets[i].name;

        static int curve = 9;
        static bool loop = false, forward = true;
        static float damping = .55f;
        static tween transition;
        static timeline sequence;
        static spring response;
        const bool curve_changed = combo("Easing", labels, curve, 220.f, controls);
        const bool loop_changed = toggle("Loop keyframes", loop, {220.f, 28.f}, controls);
        slider("Spring damping", damping, 0.f, 2.f, {220.f, 42.f}, "%.2f", controls);
        if (button("Replay motion", {140.f, 32.f}, controls) || curve_changed || loop_changed || sequence.duration() == 0.f) {
            transition.play(0.f, 1.f, 1.f, presets[static_cast<std::size_t>(curve)].curve);
            const std::array keys{keyframe{0.f, 0.f}, keyframe{.45f, 1.f, easing::cubic_out},
                                  keyframe{.6f, 1.f, easing::hold}, keyframe{1.f, .45f, easing::sine_in_out}};
            sequence.play(keys, loop ? playback::ping_pong : playback::once, .1f);
            response.reset(0.f);
            forward = true;
            response.to(1.f);
        }
        ImGui::SameLine(0.f, 8.f);
        if (button("Retarget spring", {140.f, 32.f}, controls)) {
            forward = !forward;
            response.to(forward ? 1.f : 0.f);
        }

        region tracks("motion tracks", {width, 172.f});
        painter draw;
        draw.fill_rect(tracks.bounds(), t.surface, 8.f);
        const auto track = [&](float y, const char* label, float value) {
            const float start = width * .22f, end = width * .77f;
            draw.text(tracks.screen(ImVec2{12.f, y - 21.f}), label, t.text);
            draw.line(tracks.screen(ImVec2{start, y}), tracks.screen(ImVec2{end, y}), t.border, 2.f);
            draw.circle(tracks.screen(ImVec2{start + (end - start) * value, y}), 5.f, t.accent);
        };
        track(40.f, "Tween", transition.update());
        track(92.f, "Keyframes", sequence.update());
        track(144.f, "Spring", response.update({4.f, damping}));
    }
}

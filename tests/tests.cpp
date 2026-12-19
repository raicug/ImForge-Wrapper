#include <imforge/imforge.hpp>

#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>

namespace {
using namespace imforge;

int passes = 0;
int failures = 0;

void check(bool result, const char* description) {
    if (result) ++passes;
    else { ++failures; std::printf("FAILED: %s\n", description); }
}

bool near(float a, float b, float tolerance = .02f) { return std::abs(a - b) <= tolerance; }

void tweens() {
    check(ease(easing::ease_in, .5f) == .25f && ease(easing::ease_out, .5f) == .75f, "quadratic easing curves");
    check(ease(easing::ease_in_out, -.5f) == 0.f && ease(easing::ease_in_out, 1.5f) == 1.f, "easing clamps progress");
    const auto point = interpolate({0.f, 4.f}, {6.f, 2.f}, .5f);
    check(point.x == 3.f && point.y == 3.f, "animation interpolates positions");

    tween fade{.25f};
    fade.to(1.f, 1.f, easing::linear);
    check(fade.running() && fade.advance(.5f) == .625f, "tween reaches midpoint");
    fade.to(1.f, 1.f, easing::linear);
    check(fade.advance(.5f) == 1.f && !fade.running(), "same target preserves elapsed time and finishes exactly");
    fade.to(0.f, 1.f, easing::linear);
    fade.advance(.25f);
    fade.to(1.f, .5f, easing::linear);
    check(fade.value() == .75f && fade.advance(.25f) == .875f, "retargeting starts at the current value");
    fade.to(1.f, 0.f);
    check(fade.value() == 1.f && !fade.running(), "zero duration snaps even with a matching target");

    fade.play(0.f, 1.f, .5f, easing::linear, playback::repeat);
    check(fade.advance(2.125f) == .25f && fade.running(), "repeat preserves the remainder across cycles");
    fade.play(0.f, 1.f, .5f, easing::linear, playback::ping_pong);
    check(fade.advance(.5f) == 1.f && fade.advance(.125f) == .75f, "ping-pong reverses at the endpoint");
    check(fade.advance(.375f) == 0.f && fade.running(), "ping-pong starts its next cycle at the origin");
    check(fade.advance(-1.f) == 0.f && fade.advance(std::numeric_limits<float>::quiet_NaN()) == 0.f, "invalid time steps leave the tween alone");
    fade.reset(.6f);
    check(fade.value() == .6f && !fade.running(), "reset stops a loop");
    fade.to(1.f, 1.f, easing::linear);
    fade.pause();
    check(!fade.running() && fade.advance(.5f) == .6f, "paused tween preserves its position");
    fade.resume();
    check(fade.running() && near(fade.advance(.5f), .8f), "resumed tween keeps playing");
    check(ease(easing::back_out, .7f) > 1.f && ease(easing::elastic_out, .15f) > 1.f, "back and elastic curves overshoot");
    check(ease(easing::bounce_out, .5f) < ease(easing::bounce_out, 1.f / 2.75f), "bounce curve falls after contact");
    check(ease(easing::hold, .99f) == 0.f && ease(easing::hold, 1.f) == 1.f, "hold curve changes only at the end");
    constexpr easing curves[]{easing::sine_in_out, easing::quad_in_out, easing::cubic_in_out, easing::quart_in_out,
                              easing::quint_in_out, easing::circ_in_out, easing::expo_in_out, easing::elastic_in_out,
                              easing::back_in_out, easing::bounce_in_out};
    for (const auto curve : curves) {
        check(ease(curve, 0.f) == 0.f && near(ease(curve, .5f), .5f) && ease(curve, 1.f) == 1.f, "mirrored curve has exact endpoints and midpoint");
    }
}

void sequences() {
    timeline sequence;
    check(!sequence.running() && sequence.advance(1.f) == 0.f, "empty timeline is idle");
    std::array frames{keyframe{0.f, 0.f}, keyframe{.5f, 1.f, easing::cubic_in}, keyframe{1.f, .5f, easing::hold}};
    check(sequence.play(frames, playback::once, .25f), "timeline accepts a delayed sequence");
    check(sequence.advance(.125f) == 0.f && sequence.position() == 0.f, "timeline delay holds the initial value");
    check(sequence.advance(.375f) == .125f && sequence.position() == .25f, "timeline consumes the remainder after its delay");
    frames[1].value = 2.f;
    check(sequence.sample(.5f) == 1.f && sequence.sample(.875f) == 1.f, "timeline owns its keys and supports holds");
    const std::array bad{keyframe{.5f, 0.f}, keyframe{.5f, 1.f}};
    check(!sequence.play(bad) && sequence.duration() == 1.f && sequence.position() == .25f, "invalid replacement leaves the previous sequence intact");
    sequence.pause();
    check(!sequence.running() && sequence.advance(2.f) == .125f, "paused timeline freezes its value");
    check(sequence.seek(.75f) == 1.f && !sequence.running(), "scrubbing a paused timeline keeps it paused");
    sequence.resume();
    check(sequence.advance(2.f) == .5f && sequence.position() == 1.f && !sequence.running(), "one-shot timeline lands on its final key");
    check(sequence.play(frames, playback::repeat) && sequence.advance(4.25f) == .25f, "repeat consumes multiple cycles");
    check(sequence.play(frames, playback::ping_pong) && sequence.advance(1.25f) == 2.f && sequence.position() == .75f, "ping-pong samples the reverse path");
}

void springs() {
    spring bounce;
    bounce.to(1.f);
    check(bounce.advance(.18f, {3.f, .35f}) > 1.f, "underdamped spring overshoots");
    const float speed = bounce.velocity(), value = bounce.value();
    bounce.to(0.f);
    check(bounce.velocity() == speed && bounce.value() == value && !bounce.settled(), "spring retargeting keeps its momentum");
    check(bounce.advance(2.f, {3.f, .35f}) == 0.f && bounce.settled(), "damped spring settles at the target");

    spring critical, slow;
    critical.to(1.f);
    slow.to(1.f);
    const float c = critical.advance(.18f, {3.f, 1.f});
    const float s = slow.advance(.18f, {3.f, 1.8f});
    check(c > s && c < 1.f && s > 0.f, "critical and overdamped springs converge without overshoot");
    check(critical.advance(-1.f) == c && critical.advance(.25f, {0.f, .65f}) == c, "invalid spring steps leave the value unchanged");

    const spring_settings exact{4.f, .55f, 0.f, 0.f};
    spring whole, divided;
    whole.to(1.f);
    divided.to(1.f);
    whole.advance(.2f, exact);
    for (int i = 0; i < 4; ++i) divided.advance(.05f, exact);
    check(near(whole.value(), divided.value(), .0001f) && near(whole.velocity(), divided.velocity(), .0001f), "spring is stable across frame step sizes");
}

void geometry() {
    const rect a = rect::from_size({10.f, 20.f}, {200.f, 100.f});
    check(a.contains({10.f, 20.f}) && !a.contains(a.max), "half-open rectangle");
    check(near(a.inset(6.f).width(), 188.f) && a.inset(1000.f).empty(), "inset clamps");
    check(near(a.translated({4.f, 8.f}).min.y, 28.f), "translation");
    check(a.intersect(rect::from_size({900.f, 900.f}, {10.f, 10.f})).empty(), "disjoint intersection");
    check(near(a.intersect(rect::from_size({20.f, 25.f}, {30.f, 10.f})).height(), 10.f), "intersection");
    check(mix(rgba(0, 0, 0), rgba(100, 200, 255), .5f) == rgba(50, 100, 128), "color interpolation");
    check(opacity(rgba(1, 2, 3, 200), .5f) == rgba(1, 2, 3, 100), "alpha");
    check(near(approach(0.f, 1.f, 10.f, 1.f), 1.f), "exponential approach");
    const auto b = aligned(a, {20.f, 30.f}, align::end, align::center);
    check(near(b.min.x, 190.f) && near(b.min.y, 55.f), "alignment");
    const auto cell = grid_cell(a, 2, 2, 1, 1, {10.f, 10.f});
    check(near(cell.width(), 95.f) && near(cell.min.x, 115.f) && near(cell.min.y, 75.f), "grid cell");
    check(grid_cell(a, 0, 1, 0, 0).empty(), "invalid grid");
    const auto centered = constrain_axis(20.f, 40.f, 100.f, 160.f, pin::center);
    check(near(centered.start, 50.f) && near(centered.size, 40.f), "center pin keeps size");
    const auto stretched = constrain_axis(20.f, 40.f, 100.f, 50.f, pin::stretch, 10.f);
    check(near(stretched.start, 20.f) && near(stretched.size, 10.f), "stretch pin clamps to minimum");
    std::array<rect, 3> result{};
    const std::array<flex_item, 3> items{{{40.f, 1.f, 1.f, 20.f, 50.f, 20.f}, {40.f, 2.f, 1.f, 20.f}, {20.f, 0.f, 1.f, 20.f}}};
    flex(a, items, result, axis::horizontal, 10.f, align::center);
    check(near(result[0].width(), 50.f) && near(result[1].width(), 110.f) && near(result[2].width(), 20.f), "flex redistributes at max");
    check(near(result[0].min.y, 60.f) && near(result[2].max.x, 210.f), "flex cross alignment");
    flex(rect::from_size({}, {80.f, 50.f}), items, result, axis::horizontal, 5.f);
    check(near(result[0].width(), 25.f) && near(result[1].width(), 25.f) && near(result[2].width(), 20.f), "flex shrinks at min");
    const std::array<flex_item, 2> fixed{{{20.f, 0.f, 0.f}, {20.f, 0.f, 0.f}}};
    flex(a, fixed, result, axis::vertical, 0.f, align::stretch, justify::between);
    check(near(result[0].min.y, 20.f) && near(result[1].max.y, 120.f) && near(result[1].width(), 200.f), "vertical flex and justify");
    path p;
    p.move_to({0.f, 0.f}).quadratic_to({2.f, 3.f}, {5.f, 5.f}, 4).cubic_to({6.f, 7.f}, {8.f, 9.f}, {10.f, 11.f}, 5);
    check(p.points().size() == 10 && near(p.points().back().x, 10.f), "Bezier sampling");
    p.translate({1.f, 2.f});
    check(near(p.points().front().y, 2.f), "path translation");
    p.clear().arc({0.f, 0.f}, 10.f, 0.f, 6.2831853f, 32).close();
    check(p.points().size() == 32, "closed arc removes duplicate endpoint");
}

struct state {
    int clicks{};
    bool checked{};
    bool tick_visible{};
    control_style check_style{};
    notifications queue;
    int pinned = -1;
    rect plot{};
    int graph_hover = -1;
    bool switched{};
    bool radio_selected{};
    bool disabled_value{};
    float slider_value = .2f;
    int integer = 2;
    float low = .2f, high = .8f;
    float dial = .4f;
    int segment = 0;
    int combo_index = 0;
    rect search_bounds{};
    std::array<char, 32> query{};
    std::array<char, 64> text{};
    key_binding binding{};
    std::array<rect, 12> bounds{};
    bool mesh_ok{};
    bool colored_mesh_ok{};
    bool draw_ok{};
    bool coverage_ok{};
    bool gradient_stops_ok{};
};

rect last_rect() { return {ImGui::GetItemRectMin(), ImGui::GetItemRectMax()}; }

void draw(state& s) {
    ImGui::SetNextWindowPos({0.f, 0.f}, ImGuiCond_Always);
    ImGui::SetNextWindowSize({800.f, 680.f}, ImGuiCond_Always);
    window w("Test", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);
    if (!w) return;
    region panel("test", {760.f, 640.f});
    panel.place(ImVec2{12.f, 12.f});
    if (button("Click##button", {150.f, 28.f})) ++s.clicks;
    s.bounds[0] = last_rect();
    panel.place(ImVec2{12.f, 52.f});
    auto& tick_vertices = ImGui::GetWindowDrawList()->VtxBuffer;
    const int first = tick_vertices.Size;
    s.check_style.check = rgba(231, 27, 178);
    checkbox("Check", s.checked, {150.f, 28.f}, s.check_style);
    s.tick_visible = false;
    for (int i = first; i < tick_vertices.Size; ++i) {
        const auto ink = tick_vertices[i].col;
        if ((ink & ~IM_COL32_A_MASK) == (s.check_style.check & ~IM_COL32_A_MASK) && (ink & IM_COL32_A_MASK))
            s.tick_visible = true;
    }
    s.bounds[1] = last_rect();
    panel.place(ImVec2{12.f, 92.f});
    toggle("Toggle", s.switched, {150.f, 28.f});
    s.bounds[2] = last_rect();
    panel.place(ImVec2{12.f, 132.f});
    if (radio("Radio", s.radio_selected, {150.f, 28.f})) s.radio_selected = true;
    s.bounds[3] = last_rect();
    panel.place(ImVec2{12.f, 172.f});
    slider("Float", s.slider_value, 0.f, 1.f, {220.f, 42.f});
    s.bounds[4] = last_rect();
    panel.place(ImVec2{12.f, 230.f});
    slider("Integer", s.integer, 0, 10, {220.f, 42.f});
    s.bounds[5] = last_rect();
    panel.place(ImVec2{12.f, 288.f});
    range_slider("Range", s.low, s.high, 0.f, 1.f, {220.f, 42.f});
    s.bounds[6] = last_rect();
    panel.place(ImVec2{12.f, 346.f});
    knob("Dial", s.dial, 0.f, 1.f, {94.f, 98.f});
    s.bounds[7] = last_rect();
    panel.place(ImVec2{12.f, 460.f});
    const char* choices[]{"One", "Two", "Three"};
    segmented("Segments", choices, s.segment, {240.f, 32.f});
    s.bounds[8] = last_rect();
    panel.place(ImVec2{12.f, 508.f});
    {
        disabled off;
        toggle("Disabled", s.disabled_value, {150.f, 28.f});
        s.bounds[9] = last_rect();
    }
    panel.place(ImVec2{12.f, 548.f});
    input("##text", s.text, "Type here", 220.f);
    s.bounds[10] = last_rect();
    panel.place(ImVec2{12.f, 590.f});
    combo("##combo", choices, s.combo_index, 220.f);
    panel.place(ImVec2{280.f, 500.f});
    keybind("Shortcut", s.binding, {220.f, 32.f});
    s.bounds[11] = last_rect();

    panel.place(ImVec2{480.f, 300.f});
    search_combo("##search", choices, s.combo_index, s.query, 180.f);
    s.search_bounds = last_rect();
    panel.place(ImVec2{480.f, 400.f});
    const float samples[]{2.f, 2.f, 2.f};
    s.graph_hover = graph("samples", samples, s.pinned, {180.f, 90.f});
    s.plot = last_rect();
    s.queue.draw();
    const painter p;
    const int before = p.native().VtxBuffer.Size;
    const rect tile = panel.screen(rect::from_size({280.f, 12.f}, {180.f, 80.f}));
    p.box(tile, {rgba(30, 30, 35), rgba(100, 110, 120), corners{2.f, 12.f, 20.f, 0.f}, 1.f, {rgba(0, 0, 0, 90)}});
    const int gradient_start = p.native().VtxBuffer.Size;
    p.gradient(tile.inset(4.f), rgba(255, 0, 0), rgba(0, 0, 255), axis::horizontal, {2.f, 12.f, 20.f, 0.f});
    bool red = false, blue = false;
    for (int i = gradient_start; i < p.native().VtxBuffer.Size; ++i) {
        const auto c = p.native().VtxBuffer[i].col;
        red |= ((c >> IM_COL32_R_SHIFT) & 255u) > 220u;
        blue |= ((c >> IM_COL32_B_SHIFT) & 255u) > 220u;
    }
    p.ellipse(panel.screen(ImVec2{390.f, 140.f}), {40.f, 22.f}, rgba(80, 190, 150), false);
    path poly;
    poly.move_to(panel.screen(ImVec2{300.f, 210.f})).line_to(panel.screen(ImVec2{400.f, 210.f}))
        .line_to(panel.screen(ImVec2{345.f, 240.f})).line_to(panel.screen(ImVec2{400.f, 270.f}))
        .line_to(panel.screen(ImVec2{300.f, 270.f})).close();
    poly.fill(p, rgba(170, 190, 250), true);
    poly.stroke(p, rgba(255, 255, 255), 1.2f);
    p.text(tile, "Gradient", rgba(255, 255, 255), align::center);
    const std::array<gradient_stop, 3> stops{{{0.f, rgba(255, 0, 0)}, {.5f, rgba(0, 255, 0)}, {1.f, rgba(0, 0, 255)}}};
    const int stop_start = p.native().VtxBuffer.Size;
    p.gradient(tile, stops, 45.f, 6.f);
    s.gradient_stops_ok = false;
    for (int i = stop_start; i < p.native().VtxBuffer.Size; ++i) s.gradient_stops_ok |= p.native().VtxBuffer[i].col == rgba(0, 255, 0);
    const std::array<coverage_run, 2> coverage{{{0, 0, 2, 128}, {2, 1, 1, 255}}};
    const int coverage_start = p.native().VtxBuffer.Size;
    p.coverage(tile, {3.f, 2.f}, coverage, rgba(100, 30, 25));
    p.masked_image(static_cast<ImTextureID>(42), tile.inset(10.f), {}, {1.f, 1.f}, tile, {3.f, 2.f}, coverage);
    s.coverage_ok = p.native().VtxBuffer.Size > coverage_start && p.native().VtxBuffer[coverage_start].col == rgba(100, 30, 25, 128);
    const std::array<ImVec2, 3> tri{panel.screen(ImVec2{480.f, 12.f}), panel.screen(ImVec2{530.f, 60.f}), panel.screen(ImVec2{470.f, 60.f})};
    const std::array<std::uint32_t, 3> indices{0, 1, 2};
    const std::array<std::uint32_t, 3> invalid{0, 1, 5};
    const auto original = p.native().Flags;
    {
        draw_clip clipped(p, panel.bounds());
        s.mesh_ok = p.triangles(tri, indices, rgba(160, 100, 220)) && !p.triangles(tri, invalid, rgba(160, 100, 220));
    }
    s.mesh_ok = s.mesh_ok && p.native().Flags == original;
    const std::array<mesh_vertex, 3> vertices{{{tri[0], {0, 0}, rgba(255, 0, 0)}, {tri[1], {1, 0}, rgba(0, 255, 0)}, {tri[2], {0, 1}, rgba(0, 0, 255)}}};
    const int start = p.native().VtxBuffer.Size;
    s.colored_mesh_ok = p.mesh(vertices, indices) && !p.mesh(vertices, invalid);
    s.colored_mesh_ok = s.colored_mesh_ok && p.native().VtxBuffer.Size == start + 3 &&
        p.native().VtxBuffer[start].col == rgba(255, 0, 0) && p.native().VtxBuffer[start + 1].col == rgba(0, 255, 0);
    s.colored_mesh_ok = s.colored_mesh_ok && p.mesh(vertices, indices, texture{static_cast<ImTextureID>(2)});
    s.draw_ok = red && blue && p.native().VtxBuffer.Size > before;
    panel.place(ImVec2{280.f, 320.f});
    progress(.72f, {180.f, 22.f}, "72%");
    panel.place(ImVec2{280.f, 390.f});
    {
        style custom;
        custom.var(ImGuiStyleVar_FrameRounding, 12.f).set(ImGuiCol_Button, rgba(255, 20, 20));
        font scoped_font(nullptr, 20.f);
        id scoped_id(10);
        button("Scoped", {130.f, 34.f});
    }
}

class harness {
public:
    state data{};
    harness() {
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.DisplaySize = {900.f, 760.f};
        io.DeltaTime = 1.f / 60.f;
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        theme{}.apply();
    }
    ~harness() { ImGui::DestroyContext(); }
    void frame() {
        ImGui::NewFrame();
        draw(data);
        ImGui::Render();
        for (ImTextureData* tex : ImGui::GetPlatformIO().Textures) {
            if (tex->Status == ImTextureStatus_WantCreate) tex->SetTexID(static_cast<ImTextureID>(1));
            if (tex->Status == ImTextureStatus_WantCreate || tex->Status == ImTextureStatus_WantUpdates) tex->SetStatus(ImTextureStatus_OK);
            else if (tex->Status == ImTextureStatus_WantDestroy) { tex->SetTexID(ImTextureID_Invalid); tex->SetStatus(ImTextureStatus_Destroyed); }
        }
    }
    void frames(int count = 2) { while (count-- > 0) frame(); }
    void move(ImVec2 p) { ImGui::GetIO().AddMousePosEvent(p.x, p.y); frames(); }
    void down(bool value) { ImGui::GetIO().AddMouseButtonEvent(0, value); frames(); }
    void click(ImVec2 p) { move(p); down(true); down(false); }
    void drag(ImVec2 from, ImVec2 to) { move(from); down(true); move(to); down(false); }
};

void widgets() {
    harness h;
    h.frames(3);
    const auto paper = theme::preset(palette::paper);
    const auto scaled = paper.scaled(1.5f);
    check(near(scaled.padding.x, paper.padding.x * 1.5f) && scaled.accent == paper.accent, "scale theme dimensions");
    check(near(paper.scaled(0.f).rounding, paper.rounding), "ignore invalid scale");
    check(grid_columns(0, 70, 4, 8) == 1 && grid_columns(218, 70, 4, 8) == 3 &&
          grid_columns(900, 70, 4, 0) == 0, "responsive column breakpoints");
    h.data.queue.push("Saved", paper.success, .05f);
    h.frame();
    check(h.data.queue.size() == 1, "notification survives a frame");
    h.frames(5);
    check(h.data.queue.size() == 0, "notification expires");
    h.click(h.data.plot.center());
    check(h.data.graph_hover == 1 && h.data.pinned == 1, "constant graph hover and pin");
    h.click(h.data.search_bounds.center());
    h.frames(3);
    ImGui::GetIO().AddInputCharactersUTF8("hRE");
    h.frames();
    check(std::strcmp(h.data.query.data(), "hRE") == 0, "search combo focuses the filter");
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Enter, true);
    h.frames();
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Enter, false);
    h.frames();
    check(h.data.combo_index == 2 && h.data.query[0] == 0, "Enter selects first matching label and clears query");
    tween timed;
    timed.to(1.f, ImGui::GetIO().DeltaTime * 2.f, easing::linear);
    const float halfway = timed.update();
    h.frames(1);
    check(near(halfway, .5f) && timed.update() == 1.f && !timed.running(), "tween can use ImGui delta time");
    check(h.data.draw_ok, "rounded gradient and concave path produce vertices");
    check(h.data.mesh_ok, "triangulated vector shape and invalid indices");
    check(h.data.colored_mesh_ok, "colored and textured mesh");
    check(h.data.coverage_ok, "coverage paints anti-aliased vector and image runs");
    check(h.data.gradient_stops_ok, "angled gradient renders its middle stop");
    check(ImGui::GetDrawData()->TotalVtxCount > 0 && ImGui::GetDrawData()->TotalIdxCount > 0, "draw data");
    h.click(h.data.bounds[0].center());
    check(h.data.clicks == 1, "button click");
    h.click(h.data.bounds[1].center());
    check(h.data.checked, "checkbox click");
    h.frames(14);
    h.click(h.data.bounds[1].center());
    check(!h.data.checked && h.data.tick_visible, "tick remains visible during fade out");
    h.frames(14);
    check(!h.data.tick_visible, "tick disappears after fade");
    h.data.check_style.blend = .5f;
    h.frame();
    check(h.data.tick_visible && !h.data.checked, "manual blend only affects drawing");
    h.data.check_style.blend = -1.f;
    h.data.check_style.animation.duration = 0.f;
    h.data.checked = true;
    h.frame();
    check(h.data.tick_visible, "zero duration shows tick immediately");
    h.click(h.data.bounds[2].center());
    check(h.data.switched, "toggle click");
    h.click(h.data.bounds[3].center());
    check(h.data.radio_selected, "radio click");
    const rect f = h.data.bounds[4];
    h.drag({f.min.x + 45.f, f.center().y}, {f.max.x - 12.f, f.center().y});
    check(h.data.slider_value > .95f, "float slider drag");
    const rect i = h.data.bounds[5];
    h.click({i.max.x - 10.f, i.center().y});
    check(h.data.integer == 10, "integer slider click");
    const rect r = h.data.bounds[6];
    h.drag({r.min.x + 48.f, r.center().y}, {r.min.x + 80.f, r.center().y});
    check(h.data.low > .25f && near(h.data.high, .8f), "low range handle");
    h.drag({r.min.x + 170.f, r.center().y}, {r.max.x - 11.f, r.center().y});
    check(h.data.high > .95f && h.data.low < h.data.high, "high range handle");
    h.data.low = h.data.high = 1.f;
    h.drag({r.max.x - 10.f, r.center().y}, r.center());
    check(near(h.data.low, .5f) && h.data.high == 1.f, "split overlapping handles at maximum");
    h.data.low = h.data.high = 0.f;
    h.drag({r.min.x + 10.f, r.center().y}, r.center());
    check(h.data.low == 0.f && near(h.data.high, .5f), "split overlapping handles at minimum");
    const rect k = h.data.bounds[7];
    h.drag(k.center(), {k.center().x, k.center().y - 40.f});
    check(h.data.dial > .55f, "knob drag");
    const rect sg = h.data.bounds[8];
    h.click({sg.max.x - 10.f, sg.center().y});
    check(h.data.segment == 2, "segmented button");
    h.click(h.data.bounds[9].center());
    check(!h.data.disabled_value, "disabled widget ignores input");
    h.click(h.data.bounds[10].center());
    ImGui::GetIO().AddInputCharactersUTF8("Imforge");
    h.frames();
    check(std::strcmp(h.data.text.data(), "Imforge") == 0, "native text input");
    h.click(h.data.bounds[11].center());
    check(h.data.binding.capturing, "keybind capture begins");
    ImGui::GetIO().AddKeyEvent(ImGuiKey_LeftCtrl, true);
    ImGui::GetIO().AddKeyEvent(ImGuiMod_Ctrl, true);
    h.frames();
    ImGui::GetIO().AddKeyEvent(ImGuiKey_K, true);
    h.frames();
    ImGui::GetIO().AddKeyEvent(ImGuiKey_K, false);
    ImGui::GetIO().AddKeyEvent(ImGuiKey_LeftCtrl, false);
    ImGui::GetIO().AddKeyEvent(ImGuiMod_Ctrl, false);
    h.frames();
    check(h.data.binding.chord == (ImGuiMod_Ctrl | ImGuiKey_K) && !h.data.binding.capturing, "keybind captures chord");
    h.click(h.data.bounds[11].center());
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Backspace, true);
    h.frames();
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Backspace, false);
    h.frames();
    check(h.data.binding.chord == 0 && !h.data.binding.capturing, "keybind clears");
    check(label("Name##stable") == "Name" && label("##hidden").empty(), "visual labels");
}
}

int main() {
    tweens();
    sequences();
    springs();
    geometry();
    widgets();
    std::printf("%d passed, %d failed\n", passes, failures);
    return failures ? 1 : 0;
}

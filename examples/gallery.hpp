#pragma once

#include <imforge/imforge.hpp>
#include <array>
#include <cmath>

namespace showcase {
using namespace imforge;

inline notifications notices;

inline void gallery(const theme& t, control_style ui, int smoke_index) {
    struct sample { const char* title; const char* code; };
    static constexpr sample samples[]{
        {"Toggle", "static bool on = true;\ntoggle(\"Enabled\", on, {-1, 36});"},
        {"Checkbox", "static bool on = true;\ncheckbox(\"Soft shadows\", on);"},
        {"Slider", "static float gain = .6f;\nslider(\"Gain\", gain, 0.f, 1.f);"},
        {"Range slider", "static float a = .2f, b = .8f;\nrange_slider(\"Levels\", a, b, 0.f, 1.f);"},
        {"Searchable combo", "static int i = 0;\nstatic char query[64]{};\nconst char* names[]{\"Oslo\", \"Paris\", \"Tokyo\"};\nsearch_combo(\"City\", names, i, query);"},
        {"Multi-select", "static bool flags[3]{};\nconst char* names[]{\"Red\", \"Green\", \"Blue\"};\nmulti_combo(\"Channels\", names, flags);"},
        {"Keybind", "static key_binding key;\nkeybind(\"Shortcut\", key);"},
        {"Colour picker", "static ImVec4 ink{.3f,.7f,.9f,1};\ncolor_picker(\"Ink\", ink);"},
        {"Toast and tooltip", "static notifications queue;\nif (button(\"Save\")) queue.push(\"Saved\", theme{}.success);\ntooltip(\"Save changes\", .35f);\nqueue.draw();"},
        {"Loading skeleton", "skeleton({-1, 42});\nskeleton({150, 16});"},
        {"Tabs", "static int page = 0;\nconst char* pages[]{\"Mix\", \"Edit\", \"Export\"};\nsegmented(\"pages\", pages, page);"},
        {"Knob", "static float amount = .5f;\nknob(\"Amount\", amount, 0.f, 1.f);"},
        {"Graph", "static int pin = -1;\nconst float data[]{1,4,2,8,5,9};\ngraph(\"Signal\", data, pin);"},
        {"Table", "const char* cols[]{\"Index\", \"Square\"};\ndata_table(\"Values\", cols, 8, [](int r, int c) {\n    ImGui::Text(\"%d\", c ? r*r : r);\n});"},
        {"Responsive grid", "responsive_grid(\"tiles\", 6, 120, [](int i) {\n    ImGui::Text(\"Tile %d\", i + 1);\n});"}
    };
    static int current = 0;
    if (smoke_index >= 0) current = smoke_index % int(std::size(samples));
    static ImGuiTextFilter filter;
    static float radius = 7.f, duration = .18f, border = 1.f;
    static bool on = true, flags[3]{true, true, false};
    static int city = 0, tab = 0, pin = -1;
    static char query[64]{};
    static key_binding key;
    static float gain = .6f, a = .2f, b = .8f;
    static ImVec4 ink{.3f,.7f,.9f,1};
    const float width = ImGui::GetContentRegionAvail().x;
    const bool compact = width < 38.f * ImGui::GetFontSize();
    scroll("catalog", {compact ? -1.f : width * .27f, compact ? 140.f : 0.f}, [&] {
        ImGui::TextDisabled("Find a component");
        filter.Draw("##search", -1.f);
        bool found = false;
        for (int i = 0; i < int(std::size(samples)); ++i) {
            if (!filter.PassFilter(samples[i].title)) continue;
            found = true;
            if (selectable(samples[i].title, i == current, {-1, 0}, ui)) current = i;
        }
        if (!found) ImGui::TextDisabled("No matches");
    });
    if (!compact) ImGui::SameLine();
    scroll("inspector", {}, [&] {
        heading(samples[current].title, t);
        ui.rounding = radius;
        ui.border_width = border;
        if (t.motion.duration > 0.f) ui.animation.duration = duration;
        card("Preview", [&] {
            const char* cities[]{"Oslo", "Paris", "Tokyo", "Vienna", "Lisbon", "Seoul"};
            const char* channels[]{"Red", "Green", "Blue"};
            const char* pages[]{"Mix", "Edit", "Export"};
            const char* cols[]{"Index", "Square"};
            const float data[]{1,4,2,8,5,9};
            switch (current) {
            case 0: toggle("Enabled", on, {-1, ui.height}, ui); break;
            case 1: checkbox("Soft shadows", on, {}, ui); break;
            case 2: slider("Gain", gain, 0.f, 1.f, {-1, 0}, "%.2f", ui); break;
            case 3: range_slider("Levels", a, b, 0.f, 1.f, {-1, 0}, ui); break;
            case 4: search_combo("City", cities, city, query, 0, ui); break;
            case 5: multi_combo("Channels", channels, flags, 0, ui); break;
            case 6: keybind("Shortcut", key, {-1, 0}, ui); break;
            case 7: color_picker("Ink", ink, ImGuiColorEditFlags_NoInputs, 210.f); break;
            case 8:
                if (button("Save", {}, ui)) notices.push("Saved", t.success);
                tooltip("Save changes", .35f);
                break;
            case 9: skeleton({-1,42}, t); skeleton({150,16}, t); break;
            case 10: segmented("tabs", pages, tab, {-1,0}, ui); break;
            case 11: knob("Amount", gain, 0.f, 1.f, {}, "%.2f", ui); break;
            case 12: graph("Signal", data, pin, {-1,140}, t); break;
            case 13: data_table("Values", cols, 8, [](int r, int c) { ImGui::Text("%d", c ? r*r : r); }); break;
            case 14: responsive_grid("tiles", 6, 120, [](int i) { ImGui::Text("Tile %d", i + 1); }); break;
            }
        });
        if (current <= 6 || current == 8 || current == 10 || current == 11) {
            card("Control style", [&] {
                slider("Corner radius", radius, 0.f, 18.f, {-1, 0}, "%.1f px", control_style::from(t));
                slider("Border", border, 0.f, 4.f, {-1, 0}, "%.1f px", control_style::from(t));
                slider("Transition", duration, 0.f, .8f, {-1, 0}, "%.2f s", control_style::from(t));
            });
        }
        card("C++ example", [&] {
            ImGui::TextWrapped("%s", samples[current].code);
            if (button("Copy C++", {}, control_style::from(t))) {
                ImGui::SetClipboardText(samples[current].code);
                notices.push("Copied example", t.success);
            }
        });
    });
}

inline void monitor(const theme& t, const control_style& ui) {
    static dock_side side = dock_side::right;
    static std::array<float, 120> history{};
    static bool live = true;
    static int pin = -1;
    if (live) {
        std::rotate(history.begin(), history.begin() + 1, history.end());
        history.back() = ImGui::GetIO().DeltaTime * 1000.f;
        if (pin >= 0) --pin;
    }
    dock_panel("Monitor tools", side, 215.f, [&] {
        toggle("Record frames", live, {-1,0}, ui);
        ImGui::TextWrapped("Pause and click the graph to inspect a frame.");
        if (pin >= 0) ImGui::Text("Frame %d   %.2f ms", pin, history[pin]);
        if (button("Clear history", {}, ui)) { history.fill(0); pin = -1; }
    }, [&] {
        heading("Frame time", t);
        ImGui::Text("%.1f FPS    %.2f ms", ImGui::GetIO().Framerate, history.back());
        if (graph("History", history, pin, {-1,170}, t) >= 0 && ImGui::IsItemClicked()) live = false;
        const char* headers[]{"Frame", "Time (ms)", "Budget (60 Hz)"};
        data_table("timings", headers, int(history.size()), [&](int r, int c) {
            const int i = int(history.size()) - 1 - r;
            if (!c) ImGui::Text("%d", i);
            else if (c == 1) ImGui::Text("%.2f", history[i]);
            else ImGui::TextUnformatted(history[i] == 0 ? "-" : history[i] <= 1000.f/60 ? "Within" : "Over");
        }, 270.f);
    });
}
}

#pragma once

#include "widgets.hpp"
#include <algorithm>
#include <string>

namespace imforge {

void heading(const char* text, const theme& t = {});
void tooltip(const char* text, float delay = .45f);
void skeleton(ImVec2 size, const theme& t = {});
// Returns the hovered sample or -1. Click or use arrows to pin a sample.
int graph(const char* name, std::span<const float> samples, int& selected, ImVec2 size = {-1, 140},
          const theme& t = {});

class notifications {
    struct entry { std::string message; double expires; color marker; };
    std::vector<entry> items_;
public:
    void push(std::string_view message, color marker, float seconds = 3.f);
    void draw(const theme& t = {});
    std::size_t size() const noexcept { return items_.size(); }
};

template<class Body>
void scroll(const char* name, ImVec2 size, Body body) {
    child panel(name, size);
    if (panel) body();
}

template<class Body>
void card(const char* title, Body body) {
    child panel(title, {0, 0}, ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY);
    if (panel) {
        const auto text = label(title);
        ImGui::TextUnformatted(text.data(), text.data() + text.size());
        ImGui::Separator();
        body();
    }
}

template<class Body>
void column(Body body, float gap = -1.f) {
    group block;
    style spacing;
    if (gap >= 0.f) spacing.var(ImGuiStyleVar_ItemSpacing, {ImGui::GetStyle().ItemSpacing.x, gap});
    body();
}

// Each callback draws one content-sized group. Supply the next width for wrapping.
class row : detail::scope {
    group block_;
    float gap_;
    bool first_ = true;
public:
    explicit row(float gap = -1.f) : gap_(gap < 0.f ? ImGui::GetStyle().ItemSpacing.x : gap) {}
    template<class Body>
    void add(Body body, float next_width = 0.f) {
        const float right = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
        if (!first_ && ImGui::GetItemRectMax().x + gap_ + next_width <= right) ImGui::SameLine(0, gap_);
        first_ = false;
        column(body);
    }
};

int grid_columns(float available, float minimum, float gap, int count) noexcept;

template<class Body>
void responsive_grid(const char* name, int count, float minimum, Body cell) {
    const int cols = grid_columns(ImGui::GetContentRegionAvail().x, minimum, ImGui::GetStyle().CellPadding.x * 2, count);
    if (!cols || !ImGui::BeginTable(name, cols, ImGuiTableFlags_SizingStretchSame)) return;
    for (int i = 0; i < count; ++i) {
        ImGui::TableNextColumn();
        id scope(i);
        cell(i);
    }
    ImGui::EndTable();
}

template<class Body>
void data_table(const char* name, std::span<const char* const> headers, int rows, Body cell, float height = 0.f) {
    if (headers.empty() || headers.size() > 64 || rows < 0) return;
    const auto flags = ImGuiTableFlags_Resizable | ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH |
                       (height > 0.f ? ImGuiTableFlags_ScrollY : 0);
    if (!ImGui::BeginTable(name, static_cast<int>(headers.size()), flags, {0, height})) return;
    if (height > 0.f) ImGui::TableSetupScrollFreeze(0, 1);
    for (const auto* header : headers) ImGui::TableSetupColumn(header);
    ImGui::TableHeadersRow();
    ImGuiListClipper clipper;
    clipper.Begin(rows);
    while (clipper.Step()) {
        for (int r = clipper.DisplayStart; r < clipper.DisplayEnd; ++r) {
            id record(r);
            ImGui::TableNextRow();
            for (int c = 0; c < static_cast<int>(headers.size()); ++c) {
                id field(c);
                if (ImGui::TableSetColumnIndex(c)) cell(r, c);
            }
        }
    }
    ImGui::EndTable();
}

// Use a single selection model for a vertical sidebar and horizontal segmented tabs.
inline bool sidebar(const char* name, std::span<const char* const> entries, int& selected,
                    ImVec2 size, const control_style& appearance = {}) {
    bool changed = false;
    scroll(name, size, [&] {
        for (int i = 0; i < static_cast<int>(entries.size()); ++i) {
            id entry(i);
            if (selectable(entries[i], i == selected, {-1, 0}, appearance) && i != selected) {
                selected = i;
                changed = true;
            }
        }
    });
    return changed;
}

#ifdef IMGUI_HAS_DOCK
// Call in a host window with ImGuiConfigFlags_DockingEnable set before NewFrame.
inline ImGuiID dockspace(const char* name, ImVec2 size = {}) {
    return ImGui::DockSpace(ImGui::GetID(name), size);
}
#endif

enum class dock_side { left, right, floating };

// The panel and content share the remaining space in the current window.
template<class Panel, class Content>
void dock_panel(const char* name, dock_side& side, float width, Panel panel, Content content) {
    id scope(name);
    const auto placement = side;
    const float available = ImGui::GetContentRegionAvail().x;
    width = std::clamp(width, 1.f, std::max(1.f, available * .6f));
    const auto tools = [&] {
        if (ImGui::SmallButton("Left")) side = dock_side::left;
        ImGui::SameLine();
        if (ImGui::SmallButton("Right")) side = dock_side::right;
        ImGui::SameLine();
        if (ImGui::SmallButton("Float")) side = dock_side::floating;
        ImGui::Separator();
        panel();
    };
    if (placement == dock_side::floating) {
        ImGui::SetNextWindowSize({width, 320}, ImGuiCond_FirstUseEver);
        window floating(name);
        if (floating) tools();
    }
    if (placement == dock_side::left) {
        scroll("##tools", {width, 0}, tools);
        ImGui::SameLine();
    }
    const float reserve = placement == dock_side::right ? width + ImGui::GetStyle().ItemSpacing.x : 0.f;
    scroll("##content", {reserve ? std::max(1.f, available - reserve) : 0.f, 0}, content);
    if (placement == dock_side::right) {
        ImGui::SameLine();
        scroll("##tools", {width, 0}, tools);
    }
}

}

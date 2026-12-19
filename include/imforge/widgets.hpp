#pragma once

#include "draw.hpp"
#include <span>
#include <string_view>

namespace imforge {

struct control_style {
    color fill = rgba(31, 34, 40);
    color hovered = rgba(40, 44, 52);
    color active = rgba(50, 55, 65);
    color border = rgba(54, 58, 67);
    color text = rgba(237, 239, 243);
    color muted = rgba(143, 150, 163);
    color accent = rgba(86, 153, 255);
    color check = rgba(255, 255, 255); // tick drawn on a checked box
    color track = rgba(38, 42, 50);
    float height = 30.f;
    float rounding = 5.f;
    float border_width = 1.f;
    ImVec2 padding{10.f, 6.f};
    float check_size = 0.f; // zero keeps the default size based on the row height
    float check_thickness = 1.8f;
    float blend = -1.f; // 0..1 overrides the drawn toggle, tick or slider position, for animating it

    motion_settings animation{};
    float scale = 1.f;

    static control_style from(const theme& value) noexcept;
};

struct item_state {
    rect bounds{};
    ImGuiID id{};
    bool pressed{};
    bool hovered{};
    bool active{};
    bool focused{};
    bool visible{};
    bool activated{};
};

std::string_view label(const char* value) noexcept;
item_state interact(const char* id, ImVec2 size, ImGuiButtonFlags flags = ImGuiButtonFlags_EnableNav);

bool button(const char* label, ImVec2 size = {}, const control_style& appearance = {});
bool selectable(const char* label, bool selected, ImVec2 size = {}, const control_style& appearance = {});
bool image_button(const char* id, texture image, ImVec2 size, ImVec2 uv_min = {}, ImVec2 uv_max = {1.f, 1.f},
                  color tint = rgba(255, 255, 255), const control_style& appearance = {});
bool checkbox(const char* label, bool& value, ImVec2 size = {}, const control_style& appearance = {});
bool toggle(const char* label, bool& value, ImVec2 size = {}, const control_style& appearance = {});
bool radio(const char* label, bool selected, ImVec2 size = {}, const control_style& appearance = {});
bool slider(const char* label, float& value, float min, float max, ImVec2 size = {}, const char* format = "%.2f", const control_style& appearance = {});
bool slider(const char* label, int& value, int min, int max, ImVec2 size = {}, const char* format = "%d", const control_style& appearance = {});
bool range_slider(const char* label, float& low, float& high, float min, float max, ImVec2 size = {}, const control_style& appearance = {});
bool knob(const char* label, float& value, float min, float max, ImVec2 size = {}, const char* format = "%.2f", const control_style& appearance = {});
bool segmented(const char* id, std::span<const char* const> options, int& selected, ImVec2 size = {}, const control_style& appearance = {});
void progress(float fraction, ImVec2 size = {}, std::string_view overlay = {}, const control_style& appearance = {});
bool input(const char* label, std::span<char> buffer, const char* hint = nullptr, float width = 0.f,
           ImGuiInputTextFlags flags = 0, const control_style& appearance = {});
bool combo(const char* label, std::span<const char* const> options, int& selected, float width = 0.f,
           const control_style& appearance = {});
bool search_combo(const char* label, std::span<const char* const> options, int& selected,
                  std::span<char> filter, float width = 0.f, const control_style& appearance = {});

struct key_binding {
    ImGuiKeyChord chord{};
    bool capturing{};
};

bool keybind(const char* label, key_binding& binding, ImVec2 size = {}, const control_style& appearance = {});
bool multiline(const char* label, std::span<char> buffer, ImVec2 size = {}, ImGuiInputTextFlags flags = 0,
               const control_style& appearance = {});
bool multi_combo(const char* label, std::span<const char* const> options, std::span<bool> selected, float width = 0.f,
                 const control_style& appearance = {});
bool color_picker(const char* label, ImVec4& value, ImGuiColorEditFlags flags = 0, float width = 0.f);
bool color_edit(const char* label, ImVec4& value, ImGuiColorEditFlags flags = 0, float width = 0.f);
bool drag(const char* label, float& value, float speed = 1.f, float min = 0.f, float max = 0.f,
          float width = 0.f, const char* format = "%.2f", const control_style& appearance = {});

}

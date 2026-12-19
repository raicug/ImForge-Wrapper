# imforge

https://imforge.dev/

A small C++20 layer over Dear ImGui for building custom native interfaces. Imforge leaves context creation, platform backends, rendering, fonts, textures and application state to the host.

It adds scoped ImGui state, absolute and flex layouts, a draw-list painter and custom interactive controls. There is no retained widget tree, renderer, serialization layer or dependency other than Dear ImGui.

## Build

Requires CMake 3.20+, a C++20 compiler and Dear ImGui 1.92. The library is tested against 1.92.1 and 1.92.8.

```sh
cmake -S . -B build -DIMFORGE_IMGUI_DIR=/path/to/imgui -DIMFORGE_BUILD_TESTS=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

On Windows, add `-DIMFORGE_BUILD_EXAMPLE=ON` to build the Win32/D3D11 example. Run `imforge_example.exe` to open it, or pass `--smoke` to render 40 frames covering all showcase pages on WARP without opening a visible window.

For an existing application with its own ImGui CMake target:

```cmake
set(IMFORGE_IMGUI_TARGET imgui CACHE STRING "")
add_subdirectory(imforge)
target_link_libraries(my_app PRIVATE imforge::imforge)
```

Set the target name to match the application's target if it differs. When supplying `IMFORGE_IMGUI_DIR`, the build creates a core-only ImGui target; it does not compile platform or renderer backends unless the example is enabled. Ensure only one ImGui instance is linked into the application.

Without CMake, compile the five files in `src/` alongside your existing Dear ImGui build and add `include/` to the include path.

## Installing 1.x

Run `cmake --install build --config Release --prefix /path/to/prefix` and add that prefix to the consuming project's `CMAKE_PREFIX_PATH`. Define your ImGui target first. The package only distributes Imforge.

```cmake
set(IMFORGE_IMGUI_TARGET my_imgui)
find_package(imforge 1 CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE imforge::imforge)
```

Use the same ImGui version, compile definitions, runtime and ABI for the library and application. Rebuild the static library after changing those settings. The 1.x source compatibility policy covers documented public functions and named fields. New fields may be appended. Binary layout and internal implementation details can change. Set `IMFORGE_INSTALL=OFF` to omit install rules when embedding.

## Component studio

Run the Win32 example to open **Gallery**. Filter the list, try a control, adjust its appearance and copy its minimal C++ example. Snippets assume the umbrella header, an active window and `using namespace imforge;`. **Appearance** changes the live palette, typography, spacing, rounding, zoom and control motion. **Layout** demonstrates wrapping groups and weighted flex. **Motion** has replayable easing, keyframes and spring controls. Pass `--motion` to start there.

**Render** is a settings and custom drawing example. **Monitor** records the last 120 frame durations. Click the graph to pause and inspect a sample. Move the tools to either edge or float them in a separate ImGui window. The table scrolls independently.

## Usage

Set up Dear ImGui normally, and optionally apply a theme once after creating the context:

```cpp
#include <imforge/imforge.hpp>

imforge::theme{}.apply();
```

Draw inside the application's regular ImGui frame:

```cpp
struct settings {
    bool enabled = true;
    float exposure = 1.2f;
    int samples = 16;
};

void apply_settings(const settings& state);

void draw_settings(settings& state) {
    using namespace imforge;

    ImGui::SetNextWindowSize({380.f, 230.f}, ImGuiCond_FirstUseEver);
    window menu("Render settings");
    if (!menu) return;

    const theme palette;
    auto ui = control_style::from(palette);

    toggle("Enabled", state.enabled, {-1.f, 32.f}, ui);
    slider("Exposure", state.exposure, 0.f, 2.f, {-1.f, 44.f}, "%.2f", ui);
    slider("Samples", state.samples, 1, 64, {-1.f, 44.f}, "%d", ui);

    disabled unavailable(!state.enabled);
    if (button("Apply", {-1.f, 34.f}, ui)) {
        apply_settings(state);
    }
}
```

Custom geometry and widgets can share an absolute region:

```cpp
using namespace imforge;

region panel("properties", {300.f, 148.f});
painter draw;

const rect surface = panel.local().inset(2.f);
draw.gradient(panel.screen(surface), rgba(32, 35, 42), rgba(16, 18, 22),
              axis::vertical, {10.f, 10.f, 3.f, 3.f});

draw.text(panel.screen(ImVec2{16.f, 12.f}), "Appearance", rgba(240, 240, 245));
panel.place(ImVec2{16.f, 48.f});
toggle("Preview", state.enabled, {268.f, 30.f});

panel.place(ImVec2{16.f, 90.f});
slider("Exposure", state.exposure, 0.f, 2.f, {268.f, 44.f});
```

## API

| Header | Content |
| --- | --- |
| `core.hpp` | Colors, rectangles, easing, themes, scoped window/child/popup/group, ID, font, disabled, style and clip state |
| `animation.hpp` | Timed tweens, easing curves, looping keyframe timelines, spring motion and position interpolation |
| `layout.hpp` | Local regions, alignment, grids, weighted flex with min/max, grow/shrink, spacing and justification |
| `draw.hpp` | Filled/stroked rectangles with independent corners, gradients, layered shadows, circles, ellipses, lines, arcs, clipped text, textures, vector paths, triangulated shapes, colored/textured meshes and draw-list clipping |
| `widgets.hpp` | Custom buttons, selectable rows, checks, radio buttons, switches, sliders, ranges, knobs, segmented controls, progress and key capture; native combo, multiselect, text/drag inputs and color editors |
| `components.hpp` | Headings, delayed tooltips, notifications, skeletons, interactive graphs, responsive grids, tables, navigation and panels |
| `imforge.hpp` | All public headers |

### Theming, DPI and automatic motion

Apply the theme before `ImGui::NewFrame()`. Scale from a fixed base each frame to avoid accumulating zoom. A zero body size leaves the host font size unchanged. The Win32 example uses the monitor DPI multiplied by the user zoom and uses Segoe UI when present.

```cpp
auto base = imforge::theme::preset(imforge::palette::lagoon);
base.body_size = 16.f;
base.panel_rounding = 10.f;
base.accent = imforge::rgba(77, 211, 179);
base.motion = {.18f, imforge::easing::cubic_out};
auto current = base.scaled(1.25f);
current.apply();
auto controls = imforge::control_style::from(current);
```

Presets include `graphite`, `paper` and `lagoon`. Pass the resulting style to custom controls. The default argument uses the built-in style. Use zero for automatic control height. Explicit sizes and painter coordinates are pixels. Scale custom dimensions with `current.scale`.

Control transitions use stable item IDs and the current window's ImGui storage. Use stable IDs for dynamic lists to avoid accumulating entries. Hover, press, focus and selection interpolate separately. Dragging snaps sliders to the pointer. Model values and return values change immediately. Set `controls.animation.duration = 0.f` to disable automatic transitions. Set `controls.blend` to a normalized position to drive a checkbox, switch or single slider manually. A negative value restores automatic motion.

### Components

```cpp
using namespace imforge;
static int chosen = 0;
static char filter[64]{};
static notifications messages;
const char* cities[]{"Oslo", "Paris", "Tokyo"};
card("Destination", [&] {
    if (search_combo("City", cities, chosen, filter))
        messages.push("Destination updated", theme{}.success);
    tooltip("Type to filter cities", .35f);
});
messages.draw();
```

Press Enter to select the first result. The filter is caller-owned and matches visible labels without ASCII case sensitivity. Draw each notification queue once per frame. The latest five messages are retained until expiry. Use `skeleton` for loading placeholders. Pass finite samples and a persistent index to `graph`. A value of -1 means no pinned sample. Click or use the arrow keys to pin. The return value is the hovered index or -1.

Use `sidebar` or `segmented` with the same options and selected index. Use `dock_panel` with a persistent `dock_side` for left, right and floating positions on standard ImGui. With the docking branch, enable `ImGuiConfigFlags_DockingEnable` and submit `dockspace` in the host window before its dockable windows.

```cpp
responsive_grid("Layout", 6, 180.f, [&](int i) {
    card("Channel", [&] {
        ImGui::Text("Channel %d", i + 1);
        skeleton({-1, 18});
    });
});
```

The grid wraps at the minimum width and always provides at least one column for nonempty input. For content-sized items use a scoped `row` and call `add(callback, next_width)` per group. The width is a wrap hint. Use `column(callback, gap)` for vertical groups, `scroll(name, size, callback)` to bound content and `data_table(name, headers, row_count, cell, height)` for equal-height rows with clipping. The cell callback takes a row and column index. A positive table height enables scrolling and freezes the header. See [the gallery and monitor](examples/gallery.hpp) for complete examples.

### Layout and drawing

Rectangles are expressed as min/max coordinates. `painter` uses screen coordinates, just like ImDrawList. `region` reserves space, establishes an ID scope and optionally clips items. Use `region::screen` to convert local coordinates and `region::place` to position normal ImGui items. Items exceeding a region's bounds can still affect ImGui's layout; use a child window for a scrollable or strictly bounded container.

`flex` writes rectangles into a caller-owned span, allowing the result to be cached or allocated on the stack. Minimum sizes take precedence over available space. Overflow is not silently clipped or scaled down.

`path` is a single contour in screen coordinates; its curves are sampled into vertices. Use the concave fill mode for simple concave polygons, or pass a pre-triangulated mesh to `painter::triangles` for vector icons with holes and compound geometry. Triangles are drawn without internal antialiasing to avoid seams. Add an outline if needed. `painter::mesh` also supports per-vertex color and optional texture UVs for pre-tessellated gradients, compound paths and non-rectangular image geometry. Meshes are emitted as triangle lists and validated before drawing. Shadows are layered geometric approximations, not GPU blur.

Textures belong to the application's graphics backend. Pass the Dear ImGui texture reference to `image` or `image_button`. `masked_image` draws a texture through a coverage mask and `coverage` draws the same mask as a tinted shape. Pass an inset rectangle to `flex` to apply padding. `constrain_axis` applies a resize pin to authored coordinates.

### Widgets and state

All interactive values are owned by the caller. Labels use Dear ImGui's `##` suffix convention for stable unique IDs. All stateful ImGui calls belong inside an active frame and window on the owning thread. Scope objects are noncopyable.

Custom widgets use Dear ImGui item registration and focus, so they share the same IDs, clipping and mouse input system as native widgets. Text input, multiselect, combo boxes, native drag fields and color editing delegate to ImGui. Custom sliders support mouse dragging and focused arrow-key adjustment; hold Shift for the alternate step or range handle. Knobs use relative mouse dragging.

`key_binding` holds a keyboard chord and capture state. Click to capture, press Escape to cancel, or Backspace/Delete to clear. It captures bindings for display and application use; it does not register global shortcuts. Store application-level bindings separately from ImGui's enum values if persistent file formats need stable key identifiers.

Numeric format strings follow the matching printf type, such as `%.2f` for floats and `%d` for integers. Buffer spans for text inputs must be writable and have room for a terminating null.

### Export integration

An exporter can emit regular C++ calls to the wrapper rather than including a design interpreter. Use regions or the layout functions for parent-relative positions; emit drawing for decorations, vector paths and images; emit interactive controls with caller-owned state. The wrapper can be mixed with direct ImGui calls.

The Imforge editor's wrapper export includes a copy of these sources in the ZIP. Generated picture texture slots can be filled by the bundled DirectX 11 loader or a loader supplied by the host application.

### Animation

Keep a `tween` in the state for the element you're animating. Call `to` with the desired value and duration in seconds, then call `update` once each frame. `to` keeps running toward an unchanged target and starts from the current value when the target changes.

```cpp
static imforge::tween visibility{0.f};
visibility.to(show_panel ? 1.f : 0.f, .22f, imforge::easing::ease_out);
const float amount = visibility.update();
const ImVec2 offset = imforge::interpolate({0.f, 8.f}, {0.f, 0.f}, amount);
const auto ink = imforge::opacity(imforge::rgba(86, 153, 255), amount);
```

Use `play` to start a tween from a specific value. `playback::repeat` loops the forward motion, and `playback::ping_pong` goes back and forth. `advance(seconds)` lets the caller supply its own time step, and `reset` jumps to a value and stops playback. The existing `animation::update(target, rate)` still provides exponential smoothing.

The presets include sine, quadratic, cubic, quartic, quintic, circular, exponential, back, elastic, and bounce, each with in, out, and in-out timing. Use `hold` for an immediate change at the end of a segment. Back and elastic can produce values outside the start-to-end range. A tween can pause and resume from the current value.

For a sequence, give `timeline::play` a set of `{time, value, easing}` keyframes. The timeline copies the keys. Each key's easing applies to the motion leading into it. Times are in seconds, and playback can start after a delay. `seek` scrubs the forward timeline without changing its paused state.

```cpp
static imforge::timeline pulse;
const imforge::keyframe keys[]{
    {0.f, .25f}, {.45f, 1.f, imforge::easing::cubic_out},
    {.65f, 1.f, imforge::easing::hold}, {1.f, .25f, imforge::easing::sine_in_out}
};
if (replay) pulse.play(keys, imforge::playback::repeat, .1f);
const float glow = pulse.update();
```

Use `spring` for motion that reacts to a changing target while preserving momentum. `spring::update` takes a natural frequency in Hz and a damping ratio. Values below `1` can overshoot, `1` is critically damped, and values above `1` settle more slowly. The Win32 example's **Motion** tab compares a tween, a timeline, and a spring.

## Tests

The headless test executable creates a real Dear ImGui context, drives mouse and keyboard events, checks layout and geometry, verifies draw data, checks text input, and validates custom controls and shortcut capture. The Win32 example is independent from the library and is not required to embed it.

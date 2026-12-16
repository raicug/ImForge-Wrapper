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

On Windows, add `-DIMFORGE_BUILD_EXAMPLE=ON` to build the Win32/D3D11 example. Run `imforge_example.exe` to open it, or pass `--smoke` to render five frames on WARP without opening a visible window.

For an existing application with its own ImGui CMake target:

```cmake
set(IMFORGE_IMGUI_TARGET imgui CACHE STRING "")
add_subdirectory(imforge)
target_link_libraries(my_app PRIVATE imforge::imforge)
```

Set the target name to match the application's target if it differs. When supplying `IMFORGE_IMGUI_DIR`, the build creates a core-only ImGui target; it does not compile platform or renderer backends unless the example is enabled. Ensure only one ImGui instance is linked into the application.

Without CMake, compile the four files in `src/` alongside your existing Dear ImGui build and add `include/` to the include path.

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
| `layout.hpp` | Local regions, alignment, grids, weighted flex with min/max, grow/shrink, spacing and justification |
| `draw.hpp` | Filled/stroked rectangles with independent corners, gradients, layered shadows, circles, ellipses, lines, arcs, clipped text, textures, vector paths, triangulated shapes, colored/textured meshes and draw-list clipping |
| `widgets.hpp` | Custom buttons, selectable rows, checks, radio buttons, switches, sliders, ranges, knobs, segmented controls, progress and key capture; native combo, multiselect, text/drag inputs and color editors |
| `imforge.hpp` | All public headers |

### Layout and drawing

Rectangles are expressed as min/max coordinates. `painter` uses screen coordinates, just like ImDrawList. `region` reserves space, establishes an ID scope and optionally clips items. Use `region::screen` to convert local coordinates and `region::place` to position normal ImGui items. Items exceeding a region's bounds can still affect ImGui's layout; use a child window for a scrollable or strictly bounded container.

`flex` writes rectangles into a caller-owned span, allowing the result to be cached or allocated on the stack. Minimum sizes take precedence over available space. Overflow is not silently clipped or scaled down.

`path` is a single contour in screen coordinates; its curves are sampled into vertices. Use the concave fill mode for simple concave polygons, or pass a pre-triangulated mesh to `painter::triangles` for vector icons with holes and compound geometry. Triangles are drawn without internal antialiasing to avoid seams. Add an outline if needed. `painter::mesh` also supports per-vertex color and optional texture UVs for pre-tessellated gradients, compound paths and non-rectangular image geometry. Meshes are emitted as triangle lists and validated before drawing. Shadows are layered geometric approximations, not GPU blur.

Textures remain owned by the application's graphics backend. Pass the corresponding Dear ImGui texture reference to `image` or `image_button`. Imforge does not load files, create textures or embed fonts automatically.

### Widgets and state

All interactive values are owned by the caller. Labels use Dear ImGui's `##` suffix convention for stable unique IDs. All stateful ImGui calls belong inside an active frame and window on the owning thread. Scope objects are noncopyable.

Custom widgets use Dear ImGui item registration and focus, so they share the same IDs, clipping and mouse input system as native widgets. Text input, multiselect, combo boxes, native drag fields and color editing delegate to ImGui. Custom sliders support mouse dragging and focused arrow-key adjustment; hold Shift for the alternate step or range handle. Knobs use relative mouse dragging.

`key_binding` holds a keyboard chord and capture state. Click to capture, press Escape to cancel, or Backspace/Delete to clear. It captures bindings for display and application use; it does not register global shortcuts. Store application-level bindings separately from ImGui's enum values if persistent file formats need stable key identifiers.

Numeric format strings follow the matching printf type, such as `%.2f` for floats and `%d` for integers. Buffer spans for text inputs must be writable and have room for a terminating null.

### Export integration

An exporter can emit regular C++ calls to the wrapper rather than including a design interpreter. Use regions or the layout functions for parent-relative positions; emit drawing for decorations, vector paths and images; emit interactive controls with caller-owned state. The wrapper can be mixed with direct ImGui calls.

The browser editor's current generator is not modified by this repository. A future wrapper export mode can map richer design properties to these primitives while keeping plain Dear ImGui export available.

## Tests

The headless test executable creates a real Dear ImGui context, drives mouse and keyboard events, checks layout and geometry, verifies draw data, checks text input, and validates custom controls and shortcut capture. The Win32 example is independent from the library and is not required to embed it.

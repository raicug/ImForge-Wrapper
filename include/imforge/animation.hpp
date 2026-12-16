#pragma once

#include "core.hpp"

namespace imforge {

enum class easing { linear, ease_in, ease_out, ease_in_out };
enum class playback { once, repeat, ping_pong };

float ease(easing curve, float progress) noexcept;
ImVec2 interpolate(ImVec2 from, ImVec2 to, float progress) noexcept;

// Keep one tween per animated value, alongside the rest of the UI state.
class tween {
    float value_{};
    float from_{};
    float target_{};
    double elapsed_{};
    double duration_{};
    easing curve_ = easing::ease_out;
    playback playback_ = playback::once;
    bool running_{};

public:
    explicit tween(float initial = 0.f) noexcept;

    float value() const noexcept { return value_; }
    bool running() const noexcept { return running_; }

    void reset(float value = 0.f) noexcept;

    // Retarget from the current value. Repeating the same request does not restart it.
    void to(float target, float seconds, easing curve = easing::ease_out) noexcept;
    void play(float from, float to, float seconds, easing curve = easing::ease_in_out,
              playback mode = playback::once) noexcept;

    float advance(float seconds) noexcept;
    float update() noexcept; // Call once per frame to use ImGui's delta time.
};

}

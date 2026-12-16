#pragma once

#include "core.hpp"

#include <span>
#include <vector>

namespace imforge {

enum class easing {
    linear, ease_in, ease_out, ease_in_out,
    sine_in, sine_out, sine_in_out,
    cubic_in, cubic_out, cubic_in_out,
    expo_in, expo_out, expo_in_out,
    back_in, back_out, back_in_out,
    elastic_in, elastic_out, elastic_in_out,
    bounce_in, bounce_out, bounce_in_out,
    hold,
    quad_in_out,
    quart_in, quart_out, quart_in_out,
    quint_in, quint_out, quint_in_out,
    circ_in, circ_out, circ_in_out
};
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
    bool paused_{};

public:
    explicit tween(float initial = 0.f) noexcept;

    float value() const noexcept { return value_; }
    bool running() const noexcept { return running_ && !paused_; }

    void reset(float value = 0.f) noexcept;

    // Retarget from the current value. Repeating the same request does not restart it.
    void to(float target, float seconds, easing curve = easing::ease_out) noexcept;
    void play(float from, float to, float seconds, easing curve = easing::ease_in_out,
              playback mode = playback::once) noexcept;
    void pause() noexcept { paused_ = true; }
    void resume() noexcept { paused_ = false; }

    float advance(float seconds) noexcept;
    float update() noexcept; // Call once per frame to use ImGui's delta time.
};

struct keyframe {
    float time{}; // Seconds from the start of the timeline.
    float value{};
    easing curve = easing::linear; // Curve from the previous keyframe to this one.
};

class timeline {
    std::vector<keyframe> frames_;
    double elapsed_{};
    double delay_{};
    playback mode_ = playback::once;
    float value_{};
    bool paused_{};

public:
    // Takes a copy of a nonempty sequence with strictly increasing, nonnegative times.
    // Bad input returns false and leaves the current sequence intact.
    bool play(std::span<const keyframe> frames, playback mode = playback::once, float delay = 0.f);

    float duration() const noexcept;
    float position() const noexcept;
    float value() const noexcept { return value_; }
    bool running() const noexcept;
    void pause() noexcept { paused_ = true; }
    void resume() noexcept { paused_ = false; }

    float sample(float seconds) const noexcept;
    float seek(float seconds) noexcept;
    float advance(float seconds) noexcept;
    float update() noexcept;
};

struct spring_settings {
    float frequency = 4.f; // Natural frequency in Hz.
    float damping = .65f; // Below 1 overshoots, 1 is critical, above 1 is overdamped.
    float distance_tolerance = .001f;
    float velocity_tolerance = .01f;
};

class spring {
    float value_{};
    float target_{};
    float velocity_{};

public:
    explicit spring(float initial = 0.f) noexcept;
    float value() const noexcept { return value_; }
    float velocity() const noexcept { return velocity_; }
    bool settled() const noexcept { return value_ == target_ && velocity_ == 0.f; }

    void reset(float value = 0.f) noexcept;
    void to(float target) noexcept;
    float advance(float seconds, spring_settings settings = {}) noexcept;
    float update(spring_settings settings = {}) noexcept;
};

}

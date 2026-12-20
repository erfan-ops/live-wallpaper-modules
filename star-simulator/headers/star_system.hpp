#pragma once

#include <random>
#include <vector>
#include <chrono>

#include <types.hpp>
#include <settings.hpp>
#include <star.hpp>


class StarSystem {
public:
    StarSystem(const Settings& settings, Rect bounds);

    StarSystem(const StarSystem&) = delete;
    StarSystem& operator=(const StarSystem& other) = delete;
    StarSystem(StarSystem&&) = delete;
    StarSystem& operator=(StarSystem&&) = delete;

    void reset();
    void update(std::chrono::duration<float> dt, float mouseX, float mouseY);

    [[nodiscard]] const std::vector<Star>& stars() const noexcept { return stars_; }
    [[nodiscard]] std::vector<Star>&       stars() noexcept       { return stars_; }

    [[nodiscard]] float left() const noexcept   { return bounds_.left; }
    [[nodiscard]] float right() const noexcept  { return bounds_.right; }
    [[nodiscard]] float bottom() const noexcept { return bounds_.bottom; }
    [[nodiscard]] float top() const noexcept    { return bounds_.top; }

private:
    std::vector<Star> stars_{};
    Rect              bounds_;
    const Settings&   settings_;
};

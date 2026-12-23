#pragma once

#include <random>
#include <vector>
#include <chrono>

#include <types.hpp>
#include <settings.hpp>


class StarSystem {
public:
    StarSystem(const Settings& settings, Rect bounds);

    StarSystem(const StarSystem&) = delete;
    StarSystem& operator=(const StarSystem& other) = delete;
    StarSystem(StarSystem&&) = delete;
    StarSystem& operator=(StarSystem&&) = delete;

    void reset();
    void update(std::chrono::duration<float> dt, float mouseX, float mouseY);

    [[nodiscard]] float left() const noexcept   { return bounds_.left; }
    [[nodiscard]] float right() const noexcept  { return bounds_.right; }
    [[nodiscard]] float bottom() const noexcept { return bounds_.bottom; }
    [[nodiscard]] float top() const noexcept    { return bounds_.top; }
    [[nodiscard]] const std::vector<double>& coords() const noexcept { return coords_; }

private:
    std::vector<double> coords_{};
    std::vector<double> orgCoords_{};
    std::vector<float> speeds_{};
    Rect bounds_;
    const Settings& settings_;

    float mouseKeepDistanceSqr;
};

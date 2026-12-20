#include <star.hpp>
#include <cmath>


float Star::mouseX = 0.0f;
float Star::mouseY = 0.0f;
float Star::deltaTime = 0.0f;
Rect Star::bounds = {0.0f, 0.0f, 0.0f, 0.0f};

Star::Star(float x, float y, float speed, float angle)
    : x_(x), y_(y),
      speedx_(std::cosf(angle) * speed),
      speedy_(std::sinf(angle) * speed) {}

void Star::move() noexcept {
    x_ += speedx_ * deltaTime;
    y_ += speedy_ * deltaTime;

    if (x_ <= bounds.left) {
        speedx_ = std::abs(speedx_);
        x_ -= (x_ - bounds.left) * 2;
    } else if (x_ >= bounds.right) {
        speedx_ = -std::abs(speedx_);
        x_ -= (x_ - bounds.right) * 2;
    }

    if (y_ <= bounds.bottom) {
        speedy_ = std::abs(speedy_);
        y_ -= (y_ - bounds.bottom) * 2;
    } else if (y_ >= bounds.top) {
        speedy_ = -std::abs(speedy_);
        y_ -= (y_ - bounds.top) * 2;
    }
}

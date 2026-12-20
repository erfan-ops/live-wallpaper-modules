#include <star.hpp>
#include <cmath>


Star::MoveFunc Star::moveFunc_ = &Star::normalMove;
float Star::mouseKeepDistance = 0.0f;
float Star::mouseKeepDistanceSqr = 0.0f;
float Star::mouseX = 0.0f;
float Star::mouseY = 0.0f;


Star::Star(float x, float y, float speed, float angle)
    : x_(x), y_(y), orgx_(x), orgy_(y),
      speedx_(std::cosf(angle) * speed),
      speedy_(std::sinf(angle) * speed) {}


void Star::move(float dt, Rect bounds) noexcept {
    (this->*moveFunc_)(dt, bounds);
}

void Star::normalMove(float dt, Rect bounds) noexcept {
    orgx_ += speedx_ * dt;
    orgy_ += speedy_ * dt;

    float xdis = orgx_ - x_;
    float ydis = orgy_ - y_;

    x_ += xdis * dt;
    y_ += ydis * dt;

    if (orgx_ <= bounds.left) {
        speedx_ = std::abs(speedx_);
        orgx_ -= (orgx_ - bounds.left) * 2;
    } else if (orgx_ >= bounds.right) {
        speedx_ = -std::abs(speedx_);
        orgx_ -= (orgx_ - bounds.right) * 2;
    }

    if (orgy_ <= bounds.bottom) {
        speedy_ = std::abs(speedy_);
        orgy_ -= (orgy_ - bounds.bottom) * 2;
    } else if (orgy_ >= bounds.top) {
        speedy_ = -std::abs(speedy_);
        orgy_ -= (orgy_ - bounds.top) * 2;
    }
}

void Star::mouseMove(float dt, Rect bounds) noexcept {
    normalMove(dt, bounds);

    float mouseDistanceX = Star::mouseX - x_;
    float mouseDistanceY = Star::mouseY - y_;

    float mouseDisSqr = mouseDistanceX * mouseDistanceX + mouseDistanceY * mouseDistanceY;

    if (mouseDisSqr != 0.0f && mouseDisSqr < Star::mouseKeepDistanceSqr) {

        float ratio = Star::mouseKeepDistance / std::sqrt(mouseDisSqr);

        x_ = Star::mouseX - (mouseDistanceX * ratio);
        y_ = Star::mouseY - (mouseDistanceY * ratio);
    }
}

void Star::init(bool moveFromMouse) noexcept {
    if (moveFromMouse) {
        moveFunc_ = &Star::mouseMove;
    } else {
        moveFunc_ = &Star::normalMove;
    }
}

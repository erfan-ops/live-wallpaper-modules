#pragma once

#include <types.hpp>

class Star {
public:
    Star(float x, float y, float speed, float angle);

    float getX() const noexcept { return x_; }
    float getY() const noexcept { return y_; }

    void move() noexcept;

    static float mouseX;
    static float mouseY;
    static float deltaTime;
    static Rect bounds;

private:
    float x_;
    float y_;
    float speedx_;
    float speedy_;
};

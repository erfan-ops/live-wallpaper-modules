#pragma once

#include <types.hpp>

class Star {
public:
    Star(float x, float y, float speed, float angle);

    float getX() const noexcept { return x_; }
    float getY() const noexcept { return y_; }

    void move(float dt, Rect bounds) noexcept;

    static void init(bool moveFromMouse) noexcept;

    static float mouseX;
    static float mouseY;
    static float mouseKeepDistance;
    static float mouseKeepDistanceSqr;

private:
    void normalMove(float dt, Rect bounds) noexcept;
    void mouseMove(float dt, Rect bounds) noexcept;

    using MoveFunc = void (Star::*)(float, Rect bounds) noexcept;
    static MoveFunc moveFunc_;

    float orgx_;
    float orgy_;
    float x_;
    float y_;
    float speedx_;
    float speedy_;
};

#include "firefly.hpp"
#include "rendering.hpp"

#include <cmath>


FireFly::FireFly(float x, float y, float speed, float angle, float radius, Color color) :
    x(x),
    y(y),
    speedx(speed * std::cosf(angle)),
    speedy(speed * std::sinf(angle)),
    radius(radius),
    color(color)
{}
FireFly::FireFly() : x(0.0f), y(0.0f), speedx(0.0f), speedy(0.0f), radius(0.0f), color({ 0.0f, 0.0f , 0.0f , 0.0f }) {}

void FireFly::move(const float dt) noexcept {
    this->x += this->speedx * dt;
    this->y += this->speedy * dt;
}

void FireFly::render(const int nSegments) const {
    filledCircle(x, y, radius * color[3], color[0], color[1], color[2], color[3], nSegments);
}

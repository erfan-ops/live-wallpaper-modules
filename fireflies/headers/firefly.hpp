#pragma once

#include <types.hpp>
#include <array>

class FireFly {
public:
	float x;
	float y;
	float speedx;
	float speedy;
	float radius;
	Color color;

	FireFly();
	FireFly(float x, float y, float speed, float angle, float radius, Color color);
	void move(const float dt) noexcept;
	void render(const int nSegments) const;
};

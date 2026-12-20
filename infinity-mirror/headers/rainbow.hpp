#pragma once

#include <vector>
#include <array>

#include <types.hpp>

class Rainbow {
private:
    std::vector<Color> colors;
    float speed;
    size_t cIdx;
    float t;
    Color currentColor;
    Color nextColor;

public:
    float r, g, b, a;

    Rainbow(std::vector<Color> colors, float speed);

    void update(float dt);

};

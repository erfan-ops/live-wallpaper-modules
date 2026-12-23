#include <star_system.hpp>

#include <iostream>


namespace {

[[nodiscard]] static float randomUniform(float start, float end) {
    static thread_local std::mt19937 gen{ std::random_device{}() };
    std::uniform_real_distribution<float> dist(start, end);
    return dist(gen);
}

} // namespace


StarSystem::StarSystem(const Settings& settings, Rect bounds)
    : bounds_(bounds)
    , settings_(settings)
{
    reset();
}

void StarSystem::reset() {
    mouseKeepDistanceSqr = settings_.interaction.distanceFromMouse * settings_.interaction.distanceFromMouse;

    coords_.clear();
    coords_.reserve(static_cast<std::size_t>(settings_.stars.count) * 2U);
    orgCoords_.clear();
    orgCoords_.reserve(static_cast<std::size_t>(settings_.stars.count) * 2U);
    speeds_.clear();
    speeds_.reserve(static_cast<std::size_t>(settings_.stars.count) * 2U);

    for (int i = 0; i < settings_.stars.count; ++i) {
        const float x = randomUniform(bounds_.left, bounds_.right);
        const float y = randomUniform(bounds_.bottom, bounds_.top);

        const float speed = randomUniform(settings_.stars.minSpeed, settings_.stars.maxSpeed);
        const float angle = randomUniform(0.0f, TAU_F);
        
        coords_.emplace_back(static_cast<double>(x));
        coords_.emplace_back(static_cast<double>(y));
        orgCoords_.emplace_back(static_cast<double>(x));
        orgCoords_.emplace_back(static_cast<double>(y));
        speeds_.emplace_back(std::cosf(angle) * speed);
        speeds_.emplace_back(std::sinf(angle) * speed);
    }
}

void StarSystem::update(std::chrono::duration<float> dt, float mouseX, float mouseY) {
    float deltaTime = dt.count();

    for (int cIdx_x = 0; cIdx_x < coords_.size(); cIdx_x += 2) {
        int cIdx_y = cIdx_x + 1;

        double& orgx = orgCoords_[cIdx_x];
        double& orgy = orgCoords_[cIdx_y];
        double& x = coords_[cIdx_x];
        double& y = coords_[cIdx_y];
        float& speedx = speeds_[cIdx_x];
        float& speedy = speeds_[cIdx_y];

        orgx += speedx * deltaTime;
        orgy += speedy * deltaTime;

        float xdis = static_cast<float>(orgx - x);
        float ydis = static_cast<float>(orgy - y);

        x += xdis * deltaTime;
        y += ydis * deltaTime;

        if (orgx <= bounds_.left) {
            speedx = std::abs(speedx);
            orgx -= (orgx - bounds_.left) * 2;
        } else if (orgx >= bounds_.right) {
            speedx = -std::abs(speedx);
            orgx -= (orgx - bounds_.right) * 2;
        }

        if (orgy <= bounds_.bottom) {
            speedy = std::abs(speedy);
            orgy -= (orgy - bounds_.bottom) * 2;
        } else if (orgy >= bounds_.top) {
            speedy = -std::abs(speedy);
            orgy -= (orgy - bounds_.top) * 2;
        }

        if (settings_.interaction.mouseInteraction) {
            float mouseDistanceX = mouseX - static_cast<float>(x);
            float mouseDistanceY = mouseY - static_cast<float>(y);

            // --- Slight ellipse deformation ---
            constexpr float ellipseFactor = 1.015f;  // 1.0f = perfect circle

            float scaledX = mouseDistanceX * ellipseFactor;
            float scaledY = mouseDistanceY;

            float mouseDisSqr = scaledX * scaledX + scaledY * scaledY;

            if (mouseDisSqr != 0.0f && mouseDisSqr < mouseKeepDistanceSqr) {

                float ratio = settings_.interaction.distanceFromMouse / std::sqrt(mouseDisSqr);

                x = mouseX - (mouseDistanceX * ratio);
                y = mouseY - (mouseDistanceY * ratio);
            }
        }
    }
}

#include "logic/collision.h"
#include "scene/layout.h"

#include <cmath>
#include <glm/glm.hpp>

// Препятствие на земле, обведённое кругом: центр (x, z) и радиус r в метрах
struct Obstacle
{
    float x, z, r;
};

// Неподвижные препятствия: места объектов берутся из scene/layout.h
static const Obstacle OBSTACLES[] = {
    { LAMP_1.x,    LAMP_1.z,    0.25f },   // фонари
    { LAMP_2.x,    LAMP_2.z,    0.25f },
    { SIGNAL_1.x,  SIGNAL_1.z,  0.20f },   // светофоры
    { SIGNAL_2.x,  SIGNAL_2.z,  0.20f },
    { BARRIER_1.x, BARRIER_1.z, 0.35f },   // тумбы шлагбаумов
    { BARRIER_2.x, BARRIER_2.z, 0.35f },
    { BOOTH.x,     BOOTH.z,     1.60f }    // будка
};

// Машина обведена тремя кругами радиусом 0.9 м: в центре и на 1.4 м вперёд и назад
static const float CAR_CIRCLE_OFFSETS[3] = { -1.4f, 0.0f, 1.4f };
static const float CAR_CIRCLE_RADIUS = 0.9f;

// Центр k-го круга машины: смещение вдоль направления «вперёд» (cos, -sin)
static glm::vec2 car_circle_center(const CarState& car, int k)
{
    float offset = CAR_CIRCLE_OFFSETS[k];
    return glm::vec2(car.x + offset * cos(car.heading), car.z - offset * sin(car.heading));
}

// Пересекается ли круг (cx, cz, r) с выемкой путей вне переезда:
// полосы |x| < 1.8 м при |z| >= 3.5 м (на переезде, |z| < 3.5 м, пути закрыты настилом)
static bool circle_hits_track(float cx, float cz, float r)
{
    float dx = glm::max(fabs(cx) - 1.8f, 0.0f);   // расстояние до полосы путей по X
    float dz = glm::max(3.5f - fabs(cz), 0.0f);   // расстояние до края переезда по Z
    return dx * dx + dz * dz < r * r;
}

// Пересекается ли круг (cx, cz, r) с зоной переезда
static bool circle_hits_zone(float cx, float cz, float r)
{
    float dx = glm::max(fabs(cx) - ZONE_HALF_X, 0.0f);
    float dz = glm::max(fabs(cz) - ZONE_HALF_Z, 0.0f);
    return dx * dx + dz * dz < r * r;
}

bool car_in_zone(const CarState& car)
{
    for (int k = 0; k < 3; k++)
    {
        glm::vec2 c = car_circle_center(car, k);
        if (circle_hits_zone(c.x, c.y, CAR_CIRCLE_RADIUS))
            return true;
    }
    return false;
}

bool car_collides(const CarState& car, bool zone_closed)
{
    for (int k = 0; k < 3; k++)
    {
        glm::vec2 c = car_circle_center(car, k);
        float cx = c.x, cz = c.y;

        if (circle_hits_track(cx, cz, CAR_CIRCLE_RADIUS))
            return true;
        if (zone_closed && circle_hits_zone(cx, cz, CAR_CIRCLE_RADIUS))
            return true;
        for (const Obstacle& ob : OBSTACLES)
        {
            float dx = cx - ob.x, dz = cz - ob.z;
            float rr = CAR_CIRCLE_RADIUS + ob.r;
            if (dx * dx + dz * dz < rr * rr)   // круги пересекаются, если расстояние меньше суммы радиусов
                return true;
        }
    }
    return false;
}

#pragma once
// Модель легкового автомобиля: кузов с колёсными арками, салон со стёклами и сиденьями, фары, колёса.
// Только отрисовка; движение машины — в logic/car.

#include "render/renderer.h"

// Фары в системе машины: положение левой/правой фары (z = -/+ CAR_HEADLIGHT_Z) и направление луча
const glm::vec3 CAR_HEADLIGHT_LOCAL(2.2f, 0.75f, 0.0f);
const float CAR_HEADLIGHT_Z = 0.62f;
const glm::vec3 CAR_HEADLIGHT_DIR(1.0f, -0.08f, 0.0f);

// Корень — точка на дороге под центром машины; перед смотрит по локальной +X.
// steer_deg — угол поворота передних колёс (влево положительный),
// spin_deg — угол проворота колёс при качении, body_colour — цвет кузова.
void draw_car(const glm::mat4& root, float steer_deg, float spin_deg, const glm::vec3& body_colour,
              const Meshes& m, const Uniforms& u);

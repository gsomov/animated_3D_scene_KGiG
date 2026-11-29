#pragma once
// Уличный фонарь: основание, столб, кронштейн, корпус и светящийся рассеиватель.

#include "render/renderer.h"

// Положение источника света фонаря в системе фонаря (чуть ниже рассеивателя)
const glm::vec3 LAMP_LIGHT_LOCAL(1.5f, 5.55f, 0.0f);

// Части заданы относительно корня: основание фонаря в точке (0, 0, 0),
// столб вдоль оси Y, кронштейн вдоль оси +X. root ставит фонарь в мир.
void draw_street_lamp(const glm::mat4& root, const Meshes& m, const Uniforms& u);

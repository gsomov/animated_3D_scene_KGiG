#pragma once
// Модель поезда: тепловоз и три цистерны на тележках, со сцепками. Только отрисовка;
// движение поезда — в logic/crossing.

#include "render/renderer.h"

// Прожектор тепловоза в системе поезда (голова поезда — начало координат): положение и направление луча
const glm::vec3 TRAIN_LIGHT_LOCAL(0.0f, 3.95f, 0.1f);
const glm::vec3 TRAIN_LIGHT_DIR(0.0f, -0.1f, 1.0f);
// Середина кабины в системе поезда — по ней сортируются стёкла в прозрачном проходе
const glm::vec3 TRAIN_CAB_LOCAL(0.0f, 3.5f, -1.5f);

// Корень — голова поезда (передний торец тепловоза) на уровне верха рельсов; состав тянется назад, к -Z.
// spin_deg — угол проворота колёс.
void draw_train(const glm::mat4& root, float spin_deg, const Meshes& m, const Uniforms& u);

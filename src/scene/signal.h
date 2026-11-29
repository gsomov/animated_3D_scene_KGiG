#pragma once
// Светофор переезда (по образцу ГОСТ Р 52282) со знаком 1.3.1 «Однопутная железная дорога».

#include "render/renderer.h"

// Положение красного отсвета горящей линзы в системе светофора: x = -0.45 (левая) или 0.45 (правая)
const float SIGNAL_LENS_X = 0.45f;
const float SIGNAL_LENS_Y = 3.32f;

// Корень — основание столба; лицо светофора смотрит по локальной оси +Z.
// lit: -1 — оба фонаря погашены, 0 — горит левый, 1 — горит правый.
void draw_signal(const glm::mat4& root, int lit, const Meshes& m, const Uniforms& u);

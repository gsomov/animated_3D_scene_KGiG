#pragma once
// Шлагбаум: тумба привода и стрела на шарнире.

#include "render/renderer.h"

// Корень — основание тумбы в точке (0, 0, 0); стрела вдоль оси +Z.
// open_deg — угол подъёма стрелы: 0 — закрыт (горизонтально), 80 — открыт.
void draw_barrier(const glm::mat4& root, float open_deg, const Meshes& m, const Uniforms& u);

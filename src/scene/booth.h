#pragma once
// Будка дежурного по переезду: кирпичные стены, крыша, дверь и светящееся окно.

#include "render/renderer.h"
#include "render/texture.h"

// Положение источника света в будке (внутри, за окном) в системе будки
const glm::vec3 BOOTH_LIGHT_LOCAL(0.0f, 1.6f, 1.0f);

// Корень — центр основания; окно на передней стене (локальная +Z).
void draw_booth(const glm::mat4& root, const Meshes& m, const Textures& tex, const Uniforms& u);

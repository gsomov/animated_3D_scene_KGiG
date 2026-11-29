#include "scene/booth.h"

void draw_booth(const glm::mat4& root, const Meshes& m, const Textures& tex, const Uniforms& u)
{
    const glm::vec3 CONCRETE(0.50f, 0.50f, 0.50f);
    // Текстура кирпича 2:1 (1024 x 512): 15 рядов кладки на 1.1 м высоты, 2.2 м по ширине
    const Material WALL = textured(tex.bricks, glm::vec2(2.2f, 1.1f), glm::vec3(0.62f, 0.55f, 0.45f));
    const glm::vec3 ROOF(0.25f, 0.20f, 0.18f);
    const glm::vec3 DOOR(0.35f, 0.25f, 0.18f);
    const Material WINDOW = glowing(glm::vec3(0.9f, 0.75f, 0.45f), glm::vec3(0.6f, 0.45f, 0.2f));   // в будке горит свет

    // Фундамент
    draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 0.1f, 0.0f), glm::vec3(2.8f, 0.2f, 2.8f)), CONCRETE, u);
    // Стены: от 0.2 до 2.6 м
    draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 1.4f, 0.0f), glm::vec3(2.6f, 2.4f, 2.6f)), WALL, u);
    // Крыша со свесом 0.3 м
    draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 2.7f, 0.0f), glm::vec3(3.2f, 0.2f, 3.2f)), ROOF, u);
    // Светящееся окно на переезд и подоконник
    draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 1.6f, 1.31f), glm::vec3(1.4f, 0.9f, 0.05f)), WINDOW, u);
    draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 1.12f, 1.36f), glm::vec3(1.5f, 0.06f, 0.12f)), CONCRETE, u);
    // Дверь на боковой стене (локальная +X)
    draw_mesh(m.cube, root * box_model(glm::vec3(1.31f, 1.2f, 0.3f), glm::vec3(0.05f, 2.0f, 0.9f)), DOOR, u);
}

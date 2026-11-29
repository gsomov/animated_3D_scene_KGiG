#include "scene/street_lamp.h"

void draw_street_lamp(const glm::mat4& root, const Meshes& m, const Uniforms& u)
{
    const Material METAL = glossy(glm::vec3(0.35f, 0.37f, 0.40f), 0.4f, 32.0f);
    const Material LENS = glowing(glm::vec3(0.95f, 0.90f, 0.75f), glm::vec3(1.0f, 0.9f, 0.65f));

    // Основание: невысокий широкий цилиндр
    draw_mesh(m.cylinder, root * box_model(glm::vec3(0.0f, 0.2f, 0.0f), glm::vec3(0.3f, 0.4f, 0.3f)), METAL, u);
    // Столб: от 0.4 до 6.0 м
    draw_mesh(m.cylinder, root * box_model(glm::vec3(0.0f, 3.2f, 0.0f), glm::vec3(0.16f, 5.6f, 0.16f)), METAL, u);
    // Кронштейн: от столба на 1.6 м в сторону +X
    draw_mesh(m.cube, root * box_model(glm::vec3(0.8f, 6.0f, 0.0f), glm::vec3(1.6f, 0.1f, 0.1f)), METAL, u);
    // Корпус светильника на конце кронштейна
    draw_mesh(m.cylinder, root * box_model(glm::vec3(1.5f, 5.85f, 0.0f), glm::vec3(0.5f, 0.2f, 0.5f)), METAL, u);
    // Рассеиватель под корпусом: сплюснутая сфера
    draw_mesh(m.sphere, root * box_model(glm::vec3(1.5f, 5.75f, 0.0f), glm::vec3(0.44f, 0.16f, 0.44f)), LENS, u);
}

#include "scene/barrier.h"

#include <glm/gtc/matrix_transform.hpp>

void draw_barrier(const glm::mat4& root, float open_deg, const Meshes& m, const Uniforms& u)
{
    const glm::vec3 HOUSING(0.80f, 0.80f, 0.78f);
    const glm::vec3 DARK(0.25f, 0.25f, 0.27f);
    const glm::vec3 RED(0.80f, 0.12f, 0.10f);
    const glm::vec3 WHITE(0.92f, 0.92f, 0.92f);

    // Тумба привода
    draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 0.6f, 0.0f), glm::vec3(0.45f, 1.2f, 0.45f)), HOUSING, u);

    // Шарнир сбоку от тумбы на высоте 1 м; поворот вокруг оси X.
    // Положительный угол вокруг X опускает конец +Z, поэтому для подъёма угол отрицательный.
    glm::mat4 pivot = root
        * glm::translate(glm::mat4(1.0f), glm::vec3(0.3f, 1.0f, 0.0f))
        * glm::rotate(glm::mat4(1.0f), glm::radians(-open_deg), glm::vec3(1.0f, 0.0f, 0.0f));

    // Ось шарнира, соединяющая стрелу с тумбой
    draw_mesh(m.cube, pivot * box_model(glm::vec3(-0.06f, 0.0f, 0.0f), glm::vec3(0.2f, 0.12f, 0.12f)), DARK, u);

    // Стрела: 8 полос по 0.5 м, красные и белые через одну, от 0.15 до 4.15 м от шарнира
    for (int i = 0; i < 8; i++)
    {
        glm::vec3 colour = (i % 2 == 0) ? RED : WHITE;
        draw_mesh(m.cube, pivot * box_model(glm::vec3(0.0f, 0.0f, 0.4f + i * 0.5f), glm::vec3(0.1f, 0.1f, 0.5f)), colour, u);
    }

    // Противовес с другой стороны от шарнира
    draw_mesh(m.cube, pivot * box_model(glm::vec3(0.0f, 0.0f, -0.45f), glm::vec3(0.14f, 0.25f, 0.5f)), DARK, u);

    // Красный фонарик на конце стрелы
    draw_mesh(m.sphere, pivot * box_model(glm::vec3(0.0f, 0.09f, 4.05f), glm::vec3(0.1f, 0.08f, 0.1f)), RED, u);
}

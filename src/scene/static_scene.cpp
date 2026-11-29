#include "scene/static_scene.h"
#include "scene/layout.h"

#include <cmath>

void draw_static_scene(const Mesh& cube, const Textures& tex, const Uniforms& u)
{
    // Текстуры повторяются каждые N метров; без файла текстуры — запасной цвет
    const Material GRASS = textured(tex.grass, 4.0f, glm::vec3(0.16f, 0.26f, 0.15f));
    const Material BALLAST = textured(tex.gravel, 1.5f, glm::vec3(0.42f, 0.40f, 0.37f));
    const Material SLEEPER = textured(tex.wood, 1.5f, glm::vec3(0.30f, 0.22f, 0.16f));
    const Material RAIL = glossy(glm::vec3(0.60f, 0.60f, 0.63f), 0.8f, 32.0f);
    const Material ASPHALT = textured(tex.asphalt, 3.0f, glm::vec3(0.22f, 0.22f, 0.24f));
    const Material DECK = textured(tex.deck, 2.0f, glm::vec3(0.14f, 0.14f, 0.15f));
    const glm::vec3 MARKING(0.85f, 0.85f, 0.85f);

    // Трава 240 x 240 м с верхом на уровне GROUND_Y: две половины по обе стороны от путей,
    // между ними выемка шириной 3.6 м (|x| < 1.8), в которой лежат щебень и шпалы
    draw_mesh(cube, box_model(glm::vec3(-60.9f, (GROUND_Y - 0.1f) / 2.0f, 0.0f), glm::vec3(118.2f, GROUND_Y + 0.1f, 240.0f)), GRASS, u);
    draw_mesh(cube, box_model(glm::vec3( 60.9f, (GROUND_Y - 0.1f) / 2.0f, 0.0f), glm::vec3(118.2f, GROUND_Y + 0.1f, 240.0f)), GRASS, u);

    // Щебёночный балласт на дне выемки
    draw_mesh(cube, box_model(glm::vec3(0.0f, 0.05f, 0.0f), glm::vec3(3.6f, 0.1f, 240.0f)), BALLAST, u);

    // Шпалы с шагом 0.6 м; под настилом переезда (|z| < 3.5 м) не рисуются
    for (int i = 0; i < 400; i++)
    {
        float z = -119.7f + i * 0.6f;
        if (fabs(z) < 3.5f + 0.11f)
            continue;
        draw_mesh(cube, box_model(glm::vec3(0.0f, 0.12f, z), glm::vec3(2.7f, 0.12f, 0.22f)), SLEEPER, u);
    }

    // Рельсы: колея 1520 мм между внутренними гранями, верх на высоте ROAD_Y
    draw_mesh(cube, box_model(glm::vec3(-0.795f, 0.25f, 0.0f), glm::vec3(0.07f, 0.14f, 240.0f)), RAIL, u);
    draw_mesh(cube, box_model(glm::vec3( 0.795f, 0.25f, 0.0f), glm::vec3(0.07f, 0.14f, 240.0f)), RAIL, u);

    // Дорога: два участка по обе стороны от путей, от 2.2 до 120 м
    draw_mesh(cube, box_model(glm::vec3(-61.1f, 0.16f, 0.0f), glm::vec3(117.8f, 0.32f, 7.0f)), ASPHALT, u);
    draw_mesh(cube, box_model(glm::vec3( 61.1f, 0.16f, 0.0f), glm::vec3(117.8f, 0.32f, 7.0f)), ASPHALT, u);

    // Плиты настила переезда; между плитами и рельсами щели по 3 см
    draw_mesh(cube, box_model(glm::vec3(-1.53f, 0.16f, 0.0f), glm::vec3(1.34f, 0.32f, 7.0f)), DECK, u);
    draw_mesh(cube, box_model(glm::vec3( 0.0f,  0.16f, 0.0f), glm::vec3(1.46f, 0.32f, 7.0f)), DECK, u);
    draw_mesh(cube, box_model(glm::vec3( 1.53f, 0.16f, 0.0f), glm::vec3(1.34f, 0.32f, 7.0f)), DECK, u);

    // Прерывистая осевая линия: штрихи 2 м через 2 м, на переезде не рисуется
    for (int i = 0; i < 60; i++)
    {
        float x = -119.0f + i * 4.0f;
        if (fabs(x) < 3.2f)
            continue;
        draw_mesh(cube, box_model(glm::vec3(x, 0.325f, 0.0f), glm::vec3(2.0f, 0.01f, 0.12f)), MARKING, u);
    }

    // Сплошные линии по краям проезжей части
    for (int side = -1; side <= 1; side += 2)
    {
        draw_mesh(cube, box_model(glm::vec3(-61.2f, 0.325f, side * 3.3f), glm::vec3(117.6f, 0.01f, 0.12f)), MARKING, u);
        draw_mesh(cube, box_model(glm::vec3( 61.2f, 0.325f, side * 3.3f), glm::vec3(117.6f, 0.01f, 0.12f)), MARKING, u);
    }
}

#include "scene/car_model.h"

#include <glm/gtc/matrix_transform.hpp>

void draw_car(const glm::mat4& root, float steer_deg, float spin_deg, const glm::vec3& body_colour,
              const Meshes& m, const Uniforms& u)
{
    const Material paint = glossy(body_colour, 0.6f, 64.0f);   // глянцевая краска кузова
    const glm::vec3 DARK(0.08f, 0.08f, 0.09f);
    const Material GLASS = glass(glm::vec3(0.45f, 0.60f, 0.70f), 0.3f);    // прозрачные стёкла салона
    const glm::vec3 SEAT(0.15f, 0.12f, 0.10f);
    const Material HEAD = glowing(glm::vec3(0.95f, 0.92f, 0.80f), glm::vec3(1.0f, 0.95f, 0.8f));
    const Material TAIL = glowing(glm::vec3(0.70f, 0.05f, 0.05f), glm::vec3(0.35f, 0.0f, 0.0f));
    const glm::vec3 PLATE(0.92f, 0.92f, 0.92f);
    const glm::vec3 TYRE(0.06f, 0.06f, 0.06f);
    const Material RIM = glossy(glm::vec3(0.60f, 0.60f, 0.62f), 0.7f, 32.0f);
    const glm::vec3 AXIS_X(1.0f, 0.0f, 0.0f);
    const glm::vec3 AXIS_Y(0.0f, 1.0f, 0.0f);
    const glm::vec3 AXIS_Z(0.0f, 0.0f, 1.0f);

    // Нижняя часть кузова с колёсными арками: от 0.3 до 0.95 м над дорогой.
    // Середина между осями и свесы — на всю высоту, над колёсами — только крылья (выше 0.70 м).
    draw_mesh(m.cube, root * box_model(glm::vec3( 0.0f, 0.625f, 0.0f), glm::vec3(2.0f, 0.65f, 1.8f)), paint, u);  // середина
    draw_mesh(m.cube, root * box_model(glm::vec3( 1.9f, 0.625f, 0.0f), glm::vec3(0.4f, 0.65f, 1.8f)), paint, u);  // передний свес
    draw_mesh(m.cube, root * box_model(glm::vec3(-1.9f, 0.625f, 0.0f), glm::vec3(0.4f, 0.65f, 1.8f)), paint, u);  // задний свес
    for (int k = -1; k <= 1; k += 2)
    {
        float x = k * 1.35f;   // над передней (k = 1) и задней (k = -1) осью
        // Крыло над колёсами
        draw_mesh(m.cube, root * box_model(glm::vec3(x, 0.825f, 0.0f), glm::vec3(0.7f, 0.25f, 1.8f)), paint, u);
        // Тёмная колёсная ниша между колёсами одной оси
        draw_mesh(m.cube, root * box_model(glm::vec3(x, 0.5f, 0.0f), glm::vec3(0.7f, 0.4f, 1.0f)), DARK, u);
    }

    // Салон: крыша и четыре стойки (непрозрачные)
    draw_mesh(m.cube, root * box_model(glm::vec3(-0.2f, 1.42f, 0.0f), glm::vec3(2.0f, 0.06f, 1.6f)), paint, u);
    for (int i = 0; i < 4; i++)
    {
        float x = (i < 2) ? 0.75f : -1.15f;
        float z = (i % 2 == 0) ? 0.76f : -0.76f;
        draw_mesh(m.cube, root * box_model(glm::vec3(x, 1.185f, z), glm::vec3(0.08f, 0.47f, 0.08f)), paint, u);
    }

    // Сиденья внутри салона (видны сквозь прозрачные стёкла)
    for (int side = -1; side <= 1; side += 2)
    {
        draw_mesh(m.cube, root * box_model(glm::vec3(0.25f, 1.05f, side * 0.4f), glm::vec3(0.5f, 0.2f, 0.5f)), SEAT, u);
        draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 1.2f, side * 0.4f), glm::vec3(0.12f, 0.45f, 0.5f)), SEAT, u);
    }
    draw_mesh(m.cube, root * box_model(glm::vec3(-0.8f, 1.15f, 0.0f), glm::vec3(0.12f, 0.4f, 1.3f)), SEAT, u);

    // Стёкла салона одним прозрачным блоком (рисуются во втором, прозрачном проходе)
    draw_mesh(m.cube, root * box_model(glm::vec3(-0.2f, 1.185f, 0.0f), glm::vec3(1.9f, 0.47f, 1.52f)), GLASS, u);

    // Бамперы, решётка радиатора, номерные знаки
    draw_mesh(m.cube, root * box_model(glm::vec3( 2.12f, 0.45f, 0.0f), glm::vec3(0.08f, 0.18f, 1.84f)), DARK, u);
    draw_mesh(m.cube, root * box_model(glm::vec3(-2.12f, 0.45f, 0.0f), glm::vec3(0.08f, 0.18f, 1.84f)), DARK, u);
    draw_mesh(m.cube, root * box_model(glm::vec3( 2.11f, 0.72f, 0.0f), glm::vec3(0.03f, 0.16f, 0.7f)), DARK, u);
    draw_mesh(m.cube, root * box_model(glm::vec3( 2.17f, 0.45f, 0.0f), glm::vec3(0.02f, 0.11f, 0.52f)), PLATE, u);
    draw_mesh(m.cube, root * box_model(glm::vec3(-2.17f, 0.45f, 0.0f), glm::vec3(0.02f, 0.11f, 0.52f)), PLATE, u);

    // Фары спереди и стоп-сигналы сзади
    for (int side = -1; side <= 1; side += 2)
    {
        draw_mesh(m.cube, root * box_model(glm::vec3( 2.11f, 0.75f, side * 0.62f), glm::vec3(0.04f, 0.14f, 0.36f)), HEAD, u);
        draw_mesh(m.cube, root * box_model(glm::vec3(-2.11f, 0.78f, side * 0.65f), glm::vec3(0.04f, 0.12f, 0.30f)), TAIL, u);
    }

    // Колёса: оси на +-1.35 м от центра, колея +-0.8 м, радиус 0.32 м
    for (int i = 0; i < 4; i++)
    {
        bool front = (i < 2);
        float x = front ? 1.35f : -1.35f;
        float z = (i % 2 == 0) ? 0.8f : -0.8f;
        float outer = (z > 0.0f) ? 1.0f : -1.0f;   // наружная сторона колеса

        // Руль (только передние) поворачивает уже вращающееся колесо, поэтому стоит левее вращения.
        // Качение вперёд (+X) — поворот вокруг оси Z на отрицательный угол.
        glm::mat4 wheel = root
            * glm::translate(glm::mat4(1.0f), glm::vec3(x, 0.32f, z))
            * glm::rotate(glm::mat4(1.0f), glm::radians(front ? steer_deg : 0.0f), AXIS_Y)
            * glm::rotate(glm::mat4(1.0f), glm::radians(-spin_deg), AXIS_Z);

        // Шина: цилиндр, положенный осью вдоль Z
        draw_mesh(m.cylinder, wheel * rotated_model(glm::vec3(0.0f), AXIS_X, 90.0f, glm::vec3(0.64f, 0.22f, 0.64f)), TYRE, u);
        // Диск с наружной стороны
        draw_mesh(m.cylinder, wheel * rotated_model(glm::vec3(0.0f, 0.0f, outer * 0.115f), AXIS_X, 90.0f, glm::vec3(0.36f, 0.02f, 0.36f)), RIM, u);
        // Тёмная планка на диске, по ней видно вращение
        draw_mesh(m.cube, wheel * box_model(glm::vec3(0.0f, 0.0f, outer * 0.127f), glm::vec3(0.3f, 0.05f, 0.01f)), DARK, u);
    }
}

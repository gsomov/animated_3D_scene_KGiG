#include "scene/signal.h"

void draw_signal(const glm::mat4& root, int lit, const Meshes& m, const Uniforms& u)
{
    const glm::vec3 GREY(0.72f, 0.72f, 0.72f);
    const glm::vec3 BLACK(0.06f, 0.06f, 0.06f);
    const Material RED_ON = glowing(glm::vec3(1.0f, 0.15f, 0.10f), glm::vec3(1.0f, 0.1f, 0.05f));
    const Material RED_OFF = glossy(glm::vec3(0.25f, 0.03f, 0.03f), 0.5f, 64.0f);
    const glm::vec3 SIGN_RED(0.85f, 0.10f, 0.10f);
    const glm::vec3 WHITE(0.95f, 0.95f, 0.95f);
    const glm::vec3 AXIS_X(1.0f, 0.0f, 0.0f);
    const glm::vec3 AXIS_Z(0.0f, 0.0f, 1.0f);

    // Столб высотой 3.3 м и опорная плита
    draw_mesh(m.cylinder, root * box_model(glm::vec3(0.0f, 1.65f, 0.0f), glm::vec3(0.12f, 3.3f, 0.12f)), GREY, u);
    draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 0.02f, 0.0f), glm::vec3(0.3f, 0.04f, 0.3f)), GREY, u);

    // Релейная коробка на верху столба между фонарями
    draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 3.25f, 0.0f), glm::vec3(0.22f, 0.55f, 0.14f)), GREY, u);

    // Кронштейн: горизонтальная перекладина под фонарями
    draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 2.95f, 0.0f), glm::vec3(1.0f, 0.05f, 0.05f)), GREY, u);

    for (int side = 0; side < 2; side++)
    {
        float x = (side == 0) ? -SIGNAL_LENS_X : SIGNAL_LENS_X;
        Material lens = (lit == side) ? RED_ON : RED_OFF;

        // Вертикальная стойка кронштейна от перекладины до фонаря
        draw_mesh(m.cube, root * box_model(glm::vec3(x, 3.03f, 0.0f), glm::vec3(0.05f, 0.16f, 0.05f)), GREY, u);
        // Корпус фонаря: чёрный диск, ось вдоль +Z
        draw_mesh(m.cylinder, root * rotated_model(glm::vec3(x, SIGNAL_LENS_Y, 0.0f), AXIS_X, 90.0f, glm::vec3(0.46f, 0.10f, 0.46f)), BLACK, u);
        // Линза перед корпусом
        draw_mesh(m.cylinder, root * rotated_model(glm::vec3(x, SIGNAL_LENS_Y, 0.07f), AXIS_X, 90.0f, glm::vec3(0.30f, 0.04f, 0.30f)), lens, u);
        // Козырёк над линзой
        draw_mesh(m.cube, root * box_model(glm::vec3(x, 3.50f, 0.14f), glm::vec3(0.32f, 0.03f, 0.18f)), BLACK, u);
    }

    // Знак 1.3.1 под фонарями: две доски крест-накрест под углом +-45 градусов к горизонту.
    // Каждая доска — красный слой и поверх него более узкий белый, так получается красная кайма.
    const glm::vec3 SIGN_CENTER(0.0f, 2.25f, 0.0f);
    for (int k = 0; k < 2; k++)
    {
        float angle = (k == 0) ? 45.0f : -45.0f;
        draw_mesh(m.cube, root * rotated_model(SIGN_CENTER + glm::vec3(0.0f, 0.0f, 0.08f), AXIS_Z, angle, glm::vec3(1.25f, 0.24f, 0.02f)), SIGN_RED, u);
        draw_mesh(m.cube, root * rotated_model(SIGN_CENTER + glm::vec3(0.0f, 0.0f, 0.10f), AXIS_Z, angle, glm::vec3(1.13f, 0.12f, 0.02f)), WHITE, u);
    }
}

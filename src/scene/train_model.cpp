#include "scene/train_model.h"

#include <glm/gtc/matrix_transform.hpp>

// Цвета подвижного состава
static const glm::vec3 TRAIN_DARK(0.12f, 0.12f, 0.13f);
static const glm::vec3 TRAIN_WHEEL(0.28f, 0.24f, 0.21f);

// Сдвиг вдоль пути: матрица переноса на z метров
static glm::mat4 along(float z)
{
    return glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, z));
}

// Тележка: рама и две колёсные пары. Корень — центр тележки на уровне верха рельсов.
// Движение вперёд (+Z) — положительный поворот колёс вокруг X.
static void draw_bogie(const glm::mat4& root, float spin_deg, const Meshes& m, const Uniforms& u)
{
    const glm::vec3 AXIS_X(1.0f, 0.0f, 0.0f);
    const glm::vec3 AXIS_Z(0.0f, 0.0f, 1.0f);

    // Боковины рамы снаружи колёс и поперечная балка
    draw_mesh(m.cube, root * box_model(glm::vec3(-1.0f, 0.55f, 0.0f), glm::vec3(0.12f, 0.35f, 3.0f)), TRAIN_DARK, u);
    draw_mesh(m.cube, root * box_model(glm::vec3( 1.0f, 0.55f, 0.0f), glm::vec3(0.12f, 0.35f, 3.0f)), TRAIN_DARK, u);
    draw_mesh(m.cube, root * box_model(glm::vec3( 0.0f, 0.9f,  0.0f), glm::vec3(2.0f, 0.2f, 0.4f)), TRAIN_DARK, u);

    // Колёсные пары через 2.4 м; центр колеса на 0.5 м над рельсом (диаметр 1 м)
    for (int k = -1; k <= 1; k += 2)
    {
        glm::mat4 wheelset = root
            * glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.5f, k * 1.2f))
            * glm::rotate(glm::mat4(1.0f), glm::radians(spin_deg), AXIS_X);

        // Ось: цилиндр, положенный поперёк пути (поворот на 90 градусов вокруг Z)
        draw_mesh(m.cylinder, wheelset * rotated_model(glm::vec3(0.0f), AXIS_Z, 90.0f, glm::vec3(0.16f, 1.9f, 0.16f)), TRAIN_DARK, u);
        for (int side = -1; side <= 1; side += 2)
        {
            // Колесо над рельсом
            draw_mesh(m.cylinder, wheelset * rotated_model(glm::vec3(side * 0.795f, 0.0f, 0.0f), AXIS_Z, 90.0f, glm::vec3(1.0f, 0.12f, 1.0f)), TRAIN_WHEEL, u);
            // Тёмная планка на наружной стороне колеса, по ней видно вращение
            draw_mesh(m.cube, wheelset * box_model(glm::vec3(side * 0.86f, 0.0f, 0.0f), glm::vec3(0.01f, 0.06f, 0.6f)), TRAIN_DARK, u);
        }
    }
}

// Буферы на торце: два цилиндра, положенные осью вдоль Z
static void draw_buffers(const glm::mat4& root, float z, const Meshes& m, const Uniforms& u)
{
    for (int side = -1; side <= 1; side += 2)
        draw_mesh(m.cylinder, root * rotated_model(glm::vec3(side * 1.0f, 1.2f, z), glm::vec3(1.0f, 0.0f, 0.0f), 90.0f, glm::vec3(0.3f, 0.3f, 0.3f)), TRAIN_DARK, u);
}

// Тепловоз длиной 14 м. Корень — центр на уровне верха рельсов; кабина спереди (+Z).
static void draw_locomotive(const glm::mat4& root, float spin_deg, const Meshes& m, const Uniforms& u)
{
    const Material BODY = glossy(glm::vec3(0.15f, 0.38f, 0.22f), 0.3f, 16.0f);
    const glm::vec3 STRIPE(0.85f, 0.70f, 0.15f);
    const Material GLASS = glass(glm::vec3(0.45f, 0.60f, 0.70f), 0.35f);   // прозрачные стёкла кабины
    const Material LIGHT = glowing(glm::vec3(0.95f, 0.92f, 0.80f), glm::vec3(1.0f, 0.95f, 0.8f));

    // Рама от 1.0 до 1.4 м
    draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 1.2f, 0.0f), glm::vec3(3.0f, 0.4f, 14.0f)), TRAIN_DARK, u);
    // Тележки
    draw_bogie(root * along( 4.5f), spin_deg, m, u);
    draw_bogie(root * along(-4.5f), spin_deg, m, u);

    // Капот (машинное отделение) и жёлтая полоса вдоль него
    draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 2.6f, -1.0f), glm::vec3(2.6f, 2.4f, 11.0f)), BODY, u);
    draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 2.0f, -1.0f), glm::vec3(2.64f, 0.2f, 11.02f)), STRIPE, u);

    // Кабина машиниста спереди и её крыша
    draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 2.85f, 5.5f), glm::vec3(3.0f, 2.9f, 3.0f)), BODY, u);
    draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 4.35f, 5.5f), glm::vec3(3.1f, 0.1f, 3.1f)), TRAIN_DARK, u);

    // Стёкла кабины: лобовое и боковые
    draw_mesh(m.cube, root * box_model(glm::vec3( 0.0f,  3.5f, 7.01f), glm::vec3(2.4f, 0.7f, 0.05f)), GLASS, u);
    draw_mesh(m.cube, root * box_model(glm::vec3(-1.51f, 3.5f, 5.5f),  glm::vec3(0.05f, 0.7f, 2.0f)), GLASS, u);
    draw_mesh(m.cube, root * box_model(glm::vec3( 1.51f, 3.5f, 5.5f),  glm::vec3(0.05f, 0.7f, 2.0f)), GLASS, u);

    // Прожектор над лобовым стеклом
    draw_mesh(m.cylinder, root * rotated_model(glm::vec3(0.0f, 3.95f, 7.03f), glm::vec3(1.0f, 0.0f, 0.0f), 90.0f, glm::vec3(0.35f, 0.08f, 0.35f)), LIGHT, u);

    // Буферы спереди и сзади
    draw_buffers(root,  7.15f, m, u);
    draw_buffers(root, -7.15f, m, u);
}

// Цистерна длиной 11 м. Корень — центр на уровне верха рельсов.
static void draw_tank_car(const glm::mat4& root, float spin_deg, const Meshes& m, const Uniforms& u)
{
    const Material TANK = glossy(glm::vec3(0.08f, 0.08f, 0.09f), 0.4f, 32.0f);   // маслянистый блеск

    // Рама и тележки
    draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 1.2f, 0.0f), glm::vec3(2.8f, 0.35f, 11.0f)), TRAIN_DARK, u);
    draw_bogie(root * along( 3.6f), spin_deg, m, u);
    draw_bogie(root * along(-3.6f), spin_deg, m, u);

    // Котёл цистерны: цилиндр диаметром 2.8 м, положенный осью вдоль пути
    draw_mesh(m.cylinder, root * rotated_model(glm::vec3(0.0f, 2.75f, 0.0f), glm::vec3(1.0f, 0.0f, 0.0f), 90.0f, glm::vec3(2.8f, 10.6f, 2.8f)), TANK, u);
    // Колпак люка наверху
    draw_mesh(m.cylinder, root * box_model(glm::vec3(0.0f, 4.25f, 0.0f), glm::vec3(0.9f, 0.4f, 0.9f)), TANK, u);

    // Буферы на обоих торцах
    draw_buffers(root,  5.65f, m, u);
    draw_buffers(root, -5.65f, m, u);
}

void draw_train(const glm::mat4& root, float spin_deg, const Meshes& m, const Uniforms& u)
{
    // Тепловоз: центр на 7 м позади головы
    draw_locomotive(root * along(-7.0f), spin_deg, m, u);

    for (int k = 0; k < 3; k++)
    {
        // Сцепка в зазоре 0.8 м перед цистерной
        float coupler_z = -14.4f - k * 11.8f;
        draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 1.2f, coupler_z), glm::vec3(0.25f, 0.25f, 0.8f)), TRAIN_DARK, u);
        // Цистерна: центр через полвагона после сцепки
        float tank_z = -20.3f - k * 11.8f;
        draw_tank_car(root * along(tank_z), spin_deg, m, u);
    }
}

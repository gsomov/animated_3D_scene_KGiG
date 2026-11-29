#pragma once
// Орбитальная камера (как в практической работе 5): движется по кругу вокруг центра переезда
// и всегда смотрит в него. Стрелки влево/вправо — объезд, вверх/вниз — приближение и удаление.

#include <glm/glm.hpp>

// Состояние камеры
struct OrbitCamera
{
    float angle = 0.8f;                                  // угол на круге, радианы
    float radius = 20.0f;                                // радиус круга, м
    float height = 8.0f;                                 // высота над землёй, м
    glm::vec3 target = glm::vec3(0.0f, 0.3f, 0.0f);      // точка, куда смотрит камера (центр переезда)
};

// Нажатые клавиши управления камерой
struct CameraInput
{
    bool left, right;      // объезд по кругу
    bool closer, farther;  // приближение и удаление
};

// Обновление камеры за время dt по нажатым клавишам
void update_camera(OrbitCamera& cam, const CameraInput& input, float dt);

// Положение камеры в мире: точка на круге вокруг цели
glm::vec3 camera_position(const OrbitCamera& cam);

// Матрица вида (glm::lookAt из положения камеры в цель)
glm::mat4 camera_view(const OrbitCamera& cam);

#include "logic/camera.h"

#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

// Скорости управления и пределы приближения
static const float CAM_TURN_SPEED = 1.2f;    // радиан в секунду
static const float CAM_ZOOM_SPEED = 10.0f;   // метров в секунду
static const float CAM_MIN_RADIUS = 5.0f;
static const float CAM_MAX_RADIUS = 60.0f;

void update_camera(OrbitCamera& cam, const CameraInput& input, float dt)
{
    // Скорость умножается на dt — время кадра, поэтому движение одинаковое при любой частоте кадров
    if (input.left)    cam.angle -= CAM_TURN_SPEED * dt;
    if (input.right)   cam.angle += CAM_TURN_SPEED * dt;
    if (input.closer)  cam.radius -= CAM_ZOOM_SPEED * dt;
    if (input.farther) cam.radius += CAM_ZOOM_SPEED * dt;
    cam.radius = glm::clamp(cam.radius, CAM_MIN_RADIUS, CAM_MAX_RADIUS);
}

glm::vec3 camera_position(const OrbitCamera& cam)
{
    return glm::vec3(cam.radius * cos(cam.angle), cam.height, cam.radius * sin(cam.angle));
}

glm::mat4 camera_view(const OrbitCamera& cam)
{
    return glm::lookAt(camera_position(cam), cam.target, glm::vec3(0.0f, 1.0f, 0.0f));
}

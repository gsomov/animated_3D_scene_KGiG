#pragma once
// Отрисовка: передача матриц и материала в шейдер, вывод меша, два прохода (непрозрачный и прозрачный),
// помощники для матриц модели деталей.

#include <GL/glew.h>
#include <glm/glm.hpp>
#include "render/mesh.h"
#include "render/material.h"

// Адреса uniform-переменных, общие для всех объектов
struct Uniforms
{
    GLint model;
    GLint normal_matrix;
    GLint mat_colour;
    GLint mat_specular;
    GLint mat_shininess;
    GLint mat_emission;
    GLint mat_has_texture;
    GLint mat_tex_scale;
    GLint mat_alpha;
};

// Получение адресов uniform-переменных материала и матриц модели; выполняется один раз при запуске
Uniforms get_uniform_locations(GLuint program);

// Текущий проход отрисовки: false — непрозрачные объекты, true — прозрачные.
// Сцена рисуется в два прохода: сначала всё непрозрачное, затем стёкла поверх.
extern bool g_transparent_pass;

// Отрисовка объекта с заданной матрицей модели и материалом.
// Объект рисуется только в «своём» проходе: непрозрачный — в первом, прозрачный — во втором.
void draw_mesh(const Mesh& mesh, const glm::mat4& model, const Material& mat, const Uniforms& u);

// Перегрузка для простого цвета: объект рисуется матовым материалом этого цвета
void draw_mesh(const Mesh& mesh, const glm::mat4& model, const glm::vec3& colour, const Uniforms& u);

// Матрица модели для бруска: куб 1x1x1 растягивается до размера size и ставится центром в center
glm::mat4 box_model(const glm::vec3& center, const glm::vec3& size);

// Матрица модели для детали, повёрнутой вокруг своего центра:
// сначала масштаб до size, затем поворот на angle_deg вокруг оси axis, затем перенос в center
glm::mat4 rotated_model(const glm::vec3& center, const glm::vec3& axis, float angle_deg, const glm::vec3& size);

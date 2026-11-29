#version 400

// Входные атрибуты: 0 — координаты, 1 — нормаль (в системе объекта)
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;

// Матрицы модели, вида и проекции
uniform mat4 model;
uniform mat4 view;
uniform mat4 proj;
// Матрица для поворота нормалей в мировую систему
uniform mat3 normal_matrix;

// Нормаль в мировой системе, передаётся во фрагментный шейдер
out vec3 v_normal;

void main()
{
    v_normal = normal_matrix * normal;
    gl_Position = proj * view * model * vec4(position, 1.0);
}
#pragma once
// Геометрия: меши (массив вершин + индексы) и генерация базовых фигур — куба, цилиндра, сферы.
// Формат вершины: x, y, z, nx, ny, nz (координата и нормаль, 6 чисел).

#include <GL/glew.h>
#include <vector>

// Геометрический объект: массив вершин и число индексов для отрисовки
struct Mesh
{
    GLuint vao;
    GLsizei index_count;
};

// Набор базовых фигур, из которых собираются все объекты сцены
struct Meshes
{
    Mesh cube;
    Mesh cylinder;
    Mesh sphere;
};

// Создание объекта из готовых массивов вершин и индексов
Mesh create_mesh(const std::vector<float>& vertices, const std::vector<unsigned int>& indices);

// Куб 1x1x1 с центром в начале координат: 24 вершины (у каждой грани свои нормали) и 36 индексов
Mesh create_cube();

// Цилиндр: радиус 0.5, высота 1, ось вдоль Y, центр в начале координат.
// segments — число граней боковой поверхности (чем больше, тем круглее).
Mesh create_cylinder(int segments);

// Сфера: радиус 0.5, центр в начале координат.
// stacks — число параллелей (поясов), slices — число меридианов.
Mesh create_sphere(int stacks, int slices);

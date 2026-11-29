#version 400

// Входной атрибут 0: координаты вершины в системе объекта
layout(location = 0) in vec3 position;

// Матрицы модели, вида и проекции
uniform mat4 model;
uniform mat4 view;
uniform mat4 proj;

void main()
{
    // Объект -> мир -> камера -> экран (умножение читается справа налево)
    gl_Position = proj * view * model * vec4(position, 1.0);
}
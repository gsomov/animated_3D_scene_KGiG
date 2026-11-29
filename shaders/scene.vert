#version 400

// Входной атрибут 0: координаты вершины из VBO
layout(location = 0) in vec3 position;

void main()
{
    // Перенос координаты в пространство отсечения, w = 1 для точки
    gl_Position = vec4(position, 1.0);
}
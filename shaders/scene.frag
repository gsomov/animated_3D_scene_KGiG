#version 400

// Нормаль, интерполированная между вершинами
in vec3 v_normal;

// Цвет объекта (на этом шаге не используется)
uniform vec3 colour;

out vec4 frag_colour;

void main()
{
    // Проверка нормалей: |nx|, |ny|, |nz| выводятся как R, G, B
    frag_colour = vec4(abs(normalize(v_normal)), 1.0);
}
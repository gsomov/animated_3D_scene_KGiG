#include "render/mesh.h"

#include <cmath>
#include <iterator>
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>

Mesh create_mesh(const std::vector<float>& vertices, const std::vector<unsigned int>& indices)
{
    Mesh mesh;
    mesh.index_count = (GLsizei)indices.size();

    glGenVertexArrays(1, &mesh.vao);
    glBindVertexArray(mesh.vao);

    // Буфер вершин
    GLuint vbo = 0;
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

    // Буфер индексов; запоминается внутри VAO, пока VAO привязан
    GLuint ebo = 0;
    glGenBuffers(1, &ebo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    // Атрибут 0 — координаты: шаг 6 чисел, смещение 0
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    // Атрибут 1 — нормаль: шаг 6 чисел, смещение 3 числа
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));

    glBindVertexArray(0);
    return mesh;
}

Mesh create_cube()
{
    // На вершину 6 чисел: x, y, z, nx, ny, nz
    float vertices[] = {
        // передняя грань (z = +0.5), нормаль (0, 0, 1)
        -0.5f,-0.5f, 0.5f,  0, 0, 1,    0.5f,-0.5f, 0.5f,  0, 0, 1,
         0.5f, 0.5f, 0.5f,  0, 0, 1,   -0.5f, 0.5f, 0.5f,  0, 0, 1,
        // задняя грань (z = -0.5), нормаль (0, 0, -1)
         0.5f,-0.5f,-0.5f,  0, 0,-1,   -0.5f,-0.5f,-0.5f,  0, 0,-1,
        -0.5f, 0.5f,-0.5f,  0, 0,-1,    0.5f, 0.5f,-0.5f,  0, 0,-1,
        // левая грань (x = -0.5), нормаль (-1, 0, 0)
        -0.5f,-0.5f,-0.5f, -1, 0, 0,   -0.5f,-0.5f, 0.5f, -1, 0, 0,
        -0.5f, 0.5f, 0.5f, -1, 0, 0,   -0.5f, 0.5f,-0.5f, -1, 0, 0,
        // правая грань (x = +0.5), нормаль (1, 0, 0)
         0.5f,-0.5f, 0.5f,  1, 0, 0,    0.5f,-0.5f,-0.5f,  1, 0, 0,
         0.5f, 0.5f,-0.5f,  1, 0, 0,    0.5f, 0.5f, 0.5f,  1, 0, 0,
        // верхняя грань (y = +0.5), нормаль (0, 1, 0)
        -0.5f, 0.5f, 0.5f,  0, 1, 0,    0.5f, 0.5f, 0.5f,  0, 1, 0,
         0.5f, 0.5f,-0.5f,  0, 1, 0,   -0.5f, 0.5f,-0.5f,  0, 1, 0,
        // нижняя грань (y = -0.5), нормаль (0, -1, 0)
        -0.5f,-0.5f,-0.5f,  0,-1, 0,    0.5f,-0.5f,-0.5f,  0,-1, 0,
         0.5f,-0.5f, 0.5f,  0,-1, 0,   -0.5f,-0.5f, 0.5f,  0,-1, 0
    };

    // Каждая грань из двух треугольников: (0, 1, 2) и (0, 2, 3) внутри четвёрки вершин
    unsigned int indices[36];
    for (int face = 0; face < 6; face++)
    {
        unsigned int first = face * 4;
        indices[face * 6 + 0] = first + 0;
        indices[face * 6 + 1] = first + 1;
        indices[face * 6 + 2] = first + 2;
        indices[face * 6 + 3] = first + 0;
        indices[face * 6 + 4] = first + 2;
        indices[face * 6 + 5] = first + 3;
    }

    return create_mesh(std::vector<float>(std::begin(vertices), std::end(vertices)),
                       std::vector<unsigned int>(std::begin(indices), std::end(indices)));
}

Mesh create_cylinder(int segments)
{
    std::vector<float> v;
    std::vector<unsigned int> idx;
    const float R = 0.5f;
    const float H = 0.5f;   // половина высоты

    // Боковая поверхность: кольцо снизу и кольцо сверху, нормаль от оси
    for (int j = 0; j <= segments; j++)
    {
        float theta = glm::two_pi<float>() * j / segments;
        float c = cos(theta), s = sin(theta);
        v.insert(v.end(), { R * c, -H, R * s,   c, 0.0f, s });   // нижняя вершина
        v.insert(v.end(), { R * c,  H, R * s,   c, 0.0f, s });   // верхняя вершина
    }
    for (int j = 0; j < segments; j++)
    {
        unsigned int bottom = j * 2, top = j * 2 + 1;
        unsigned int bottom_next = bottom + 2, top_next = top + 2;
        idx.insert(idx.end(), { top, top_next, bottom });
        idx.insert(idx.end(), { top_next, bottom_next, bottom });
    }

    // Крышки: центр и отдельное кольцо с нормалью вверх (верхняя) или вниз (нижняя)
    for (int cap = 0; cap < 2; cap++)
    {
        float y = (cap == 0) ? H : -H;
        float ny = (cap == 0) ? 1.0f : -1.0f;
        unsigned int center = (unsigned int)(v.size() / 6);
        v.insert(v.end(), { 0.0f, y, 0.0f,   0.0f, ny, 0.0f });
        for (int j = 0; j <= segments; j++)
        {
            float theta = glm::two_pi<float>() * j / segments;
            v.insert(v.end(), { R * cos(theta), y, R * sin(theta),   0.0f, ny, 0.0f });
        }
        for (int j = 0; j < segments; j++)
        {
            unsigned int a = center + 1 + j, b = a + 1;
            if (cap == 0) idx.insert(idx.end(), { center, b, a });   // против часовой, если смотреть сверху
            else          idx.insert(idx.end(), { center, a, b });   // против часовой, если смотреть снизу
        }
    }
    return create_mesh(v, idx);
}

Mesh create_sphere(int stacks, int slices)
{
    std::vector<float> v;
    std::vector<unsigned int> idx;
    const float R = 0.5f;

    for (int i = 0; i <= stacks; i++)
    {
        float phi = glm::pi<float>() * i / stacks;   // от 0 (верхний полюс) до pi (нижний)
        float y = cos(phi);
        float r = sin(phi);
        for (int j = 0; j <= slices; j++)
        {
            float theta = glm::two_pi<float>() * j / slices;
            float nx = r * cos(theta), nz = r * sin(theta);
            // Нормаль сферы направлена от центра: координата, делённая на радиус
            v.insert(v.end(), { R * nx, R * y, R * nz,   nx, y, nz });
        }
    }
    for (int i = 0; i < stacks; i++)
    {
        for (int j = 0; j < slices; j++)
        {
            unsigned int a = i * (slices + 1) + j;   // вершина текущей параллели
            unsigned int b = a + slices + 1;         // вершина под ней
            idx.insert(idx.end(), { a, a + 1, b });
            idx.insert(idx.end(), { a + 1, b + 1, b });
        }
    }
    return create_mesh(v, idx);
}

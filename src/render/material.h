#pragma once
// Материалы объектов для модели освещения Фонга: цвет, блик, свечение, текстура, прозрачность.

#include <GL/glew.h>
#include <glm/glm.hpp>

// Материал объекта: то же, что структура Material во фрагментном шейдере
struct Material
{
    glm::vec3 colour;     // фоновый и диффузный коэффициенты (Ka = Kd)
    float specular;       // сила блика Ks
    float shininess;      // степень блеска
    glm::vec3 emission;   // собственное свечение
    GLuint texture = 0;   // текстура (0 — нет текстуры)
    glm::vec2 tex_scale = glm::vec2(1.0f); // размер одного повтора текстуры в метрах (по u и по v)
    float alpha = 1.0f;   // непрозрачность: 1 — непрозрачный, меньше 1 — прозрачный
};

// Матовый материал: почти без блика
Material matte(const glm::vec3& colour);

// Блестящий материал с заданной силой и степенью блика
Material glossy(const glm::vec3& colour, float specular, float shininess);

// Светящийся материал: виден ярким независимо от освещения
Material glowing(const glm::vec3& colour, const glm::vec3& emission);

// Прозрачное стекло: сильный резкий блик, alpha — доля собственного цвета стекла
Material glass(const glm::vec3& colour, float alpha);

// Матовый материал с текстурой, повторяющейся каждые scale.x метров по u и scale.y метров по v.
// Если текстура не загрузилась (0), объект рисуется запасным цветом fallback.
Material textured(GLuint texture, const glm::vec2& scale, const glm::vec3& fallback);

// То же для квадратной текстуры: одинаковый размер повтора по u и v
Material textured(GLuint texture, float scale, const glm::vec3& fallback);

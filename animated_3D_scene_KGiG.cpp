#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <stdio.h>
#include <cmath>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <iterator>
#include <glm/gtc/constants.hpp>

// Загрузка изображений из файлов; реализация библиотеки подключается в одном .cpp-файле
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

// Загрузка шейдера из файла и его компиляция.
// Возвращает номер шейдера или 0 при ошибке.
GLuint load_shader(const char* path, GLenum type)
{
    // Чтение файла целиком в строку
    std::ifstream file(path);
    if (!file.is_open())
    {
        fprintf(stderr, "ERROR: could not open shader file %s\n", path);
        return 0;
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string source = buffer.str();
    const char* source_ptr = source.c_str();

    // Создание и компиляция шейдера
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source_ptr, NULL);
    glCompileShader(shader);

    // Проверка результата компиляции
    GLint ok = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (ok != GL_TRUE)
    {
        char log[1024];
        glGetShaderInfoLog(shader, sizeof(log), NULL, log);
        fprintf(stderr, "ERROR: shader %s did not compile:\n%s\n", path, log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

// Сборка шейдерной программы из вершинного и фрагментного шейдеров.
// Возвращает номер программы или 0 при ошибке.
GLuint create_program(const char* vert_path, const char* frag_path)
{
    GLuint vs = load_shader(vert_path, GL_VERTEX_SHADER);
    GLuint fs = load_shader(frag_path, GL_FRAGMENT_SHADER);
    if (vs == 0 || fs == 0)
    {
        if (vs != 0) glDeleteShader(vs);
        if (fs != 0) glDeleteShader(fs);
        return 0;
    }

    // Связывание шейдеров в программу
    GLuint program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);

    // Отдельные шейдеры после связывания больше не нужны
    glDeleteShader(vs);
    glDeleteShader(fs);

    // Проверка результата связывания
    GLint ok = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (ok != GL_TRUE)
    {
        char log[1024];
        glGetProgramInfoLog(program, sizeof(log), NULL, log);
        fprintf(stderr, "ERROR: program (%s, %s) did not link:\n%s\n", vert_path, frag_path, log);
        glDeleteProgram(program);
        return 0;
    }
    return program;
}

// Геометрический объект: массив вершин и число индексов для отрисовки
struct Mesh
{
    GLuint vao;
    GLsizei index_count;
};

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

// Материал объекта: то же, что структура Material в шейдере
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
Material matte(const glm::vec3& colour)
{
    return { colour, 0.05f, 8.0f, glm::vec3(0.0f) };
}

// Блестящий материал с заданной силой и степенью блика
Material glossy(const glm::vec3& colour, float specular, float shininess)
{
    return { colour, specular, shininess, glm::vec3(0.0f) };
}

// Светящийся материал: виден ярким независимо от освещения
Material glowing(const glm::vec3& colour, const glm::vec3& emission)
{
    return { colour, 0.0f, 8.0f, emission };
}

// Прозрачное стекло: сильный резкий блик, alpha — доля собственного цвета стекла
Material glass(const glm::vec3& colour, float alpha)
{
    Material mat = glossy(colour, 0.9f, 128.0f);
    mat.alpha = alpha;
    return mat;
}

// Матовый материал с текстурой, повторяющейся каждые scale.x метров по u и scale.y метров по v.
// Если текстура не загрузилась (0), объект рисуется запасным цветом fallback.
Material textured(GLuint texture, const glm::vec2& scale, const glm::vec3& fallback)
{
    if (texture == 0)
        return matte(fallback);
    Material mat = matte(glm::vec3(1.0f));
    mat.texture = texture;
    mat.tex_scale = scale;
    return mat;
}

// То же для квадратной текстуры: одинаковый размер повтора по u и v
Material textured(GLuint texture, float scale, const glm::vec3& fallback)
{
    return textured(texture, glm::vec2(scale), fallback);
}

// Загрузка текстуры из файла с повторением и мипмапами.
// Возвращает номер текстурного объекта или 0, если файл не найден.
GLuint load_texture(const char* path)
{
    int width, height, channels;
    unsigned char* data = stbi_load(path, &width, &height, &channels, 0);
    if (!data)
    {
        fprintf(stderr, "WARNING: could not load texture %s, plain colour is used instead\n", path);
        return 0;
    }
    GLenum format = (channels == 4) ? GL_RGBA : GL_RGB;

    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    // Повторение текстуры по обеим осям
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    // Уменьшение — трилинейная фильтрация по мипмапам, увеличение — билинейная
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    // Анизотропная фильтрация (если поддерживается): чёткость земли под острым углом зрения
    if (GLEW_EXT_texture_filter_anisotropic)
    {
        float max_aniso = 1.0f;
        glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &max_aniso);
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, (max_aniso < 8.0f) ? max_aniso : 8.0f);
    }

    // Строки изображения без выравнивания по 4 байта (важно для RGB)
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);

    stbi_image_free(data);
    return texture;
}

// Текстуры неподвижной части сцены
struct Textures
{
    GLuint grass, asphalt, gravel, wood, deck, bricks;
};

// Максимальное число точечных источников; совпадает с MAX_POINT_LIGHTS в шейдере
const int MAX_POINT_LIGHTS = 8;

// Точечный источник света: то же, что структура PointLight в шейдере
struct PointLight
{
    glm::vec3 position;   // положение в мире
    glm::vec3 ambient;
    glm::vec3 diffuse;
    glm::vec3 specular;
    float constant;       // коэффициенты затухания 1 / (Kc + Kl * d + Kq * d^2)
    float linear;
    float quadratic;
};

// Адреса полей одного элемента массива point_lights в шейдере
struct PointLightLocations
{
    GLint position, ambient, diffuse, specular, constant, linear, quadratic;
};

// Точечный источник заданного цвета. linear и quadratic задают дальность действия
// (например, 0.09 и 0.032 — около 50 м, 0.35 и 0.44 — около 13 м).
PointLight make_point_light(const glm::vec3& position, const glm::vec3& colour, float linear, float quadratic)
{
    return { position, colour * 0.05f, colour, colour, 1.0f, linear, quadratic };
}

// Получение адресов полей элемента point_lights[index]; выполняется один раз при запуске
PointLightLocations get_point_light_locations(GLuint program, int index)
{
    std::string prefix = "point_lights[" + std::to_string(index) + "].";
    PointLightLocations loc;
    loc.position  = glGetUniformLocation(program, (prefix + "position").c_str());
    loc.ambient   = glGetUniformLocation(program, (prefix + "ambient").c_str());
    loc.diffuse   = glGetUniformLocation(program, (prefix + "diffuse").c_str());
    loc.specular  = glGetUniformLocation(program, (prefix + "specular").c_str());
    loc.constant  = glGetUniformLocation(program, (prefix + "constant").c_str());
    loc.linear    = glGetUniformLocation(program, (prefix + "linear").c_str());
    loc.quadratic = glGetUniformLocation(program, (prefix + "quadratic").c_str());
    return loc;
}

// Передача точечных источников в шейдер: число источников и параметры каждого
void upload_point_lights(const std::vector<PointLight>& lights, const PointLightLocations locs[], GLint count_loc)
{
    int n = (int)lights.size();
    if (n > MAX_POINT_LIGHTS)
        n = MAX_POINT_LIGHTS;
    glUniform1i(count_loc, n);
    for (int i = 0; i < n; i++)
    {
        glUniform3fv(locs[i].position, 1, glm::value_ptr(lights[i].position));
        glUniform3fv(locs[i].ambient, 1, glm::value_ptr(lights[i].ambient));
        glUniform3fv(locs[i].diffuse, 1, glm::value_ptr(lights[i].diffuse));
        glUniform3fv(locs[i].specular, 1, glm::value_ptr(lights[i].specular));
        glUniform1f(locs[i].constant, lights[i].constant);
        glUniform1f(locs[i].linear, lights[i].linear);
        glUniform1f(locs[i].quadratic, lights[i].quadratic);
    }
}

// Максимальное число прожекторов; совпадает с MAX_SPOT_LIGHTS в шейдере
const int MAX_SPOT_LIGHTS = 4;

// Прожектор: то же, что структура SpotLight в шейдере
struct SpotLight
{
    glm::vec3 position;    // положение в мире
    glm::vec3 direction;   // ось конуса (единичный вектор)
    glm::vec3 ambient;
    glm::vec3 diffuse;
    glm::vec3 specular;
    float constant;        // коэффициенты затухания
    float linear;
    float quadratic;
    float cut_off;         // косинус внутреннего угла конуса
    float outer_cut_off;   // косинус внешнего угла конуса
};

// Адреса полей одного элемента массива spot_lights в шейдере
struct SpotLightLocations
{
    GLint position, direction, ambient, diffuse, specular, constant, linear, quadratic, cut_off, outer_cut_off;
};

// Прожектор заданного цвета. Углы конуса задаются в градусах, в шейдер уходят их косинусы.
SpotLight make_spot_light(const glm::vec3& position, const glm::vec3& direction, const glm::vec3& colour,
                          float inner_deg, float outer_deg, float linear, float quadratic)
{
    return { position, glm::normalize(direction), glm::vec3(0.0f), colour, colour, 1.0f, linear, quadratic,
             cos(glm::radians(inner_deg)), cos(glm::radians(outer_deg)) };
}

// Получение адресов полей элемента spot_lights[index]; выполняется один раз при запуске
SpotLightLocations get_spot_light_locations(GLuint program, int index)
{
    std::string prefix = "spot_lights[" + std::to_string(index) + "].";
    SpotLightLocations loc;
    loc.position      = glGetUniformLocation(program, (prefix + "position").c_str());
    loc.direction     = glGetUniformLocation(program, (prefix + "direction").c_str());
    loc.ambient       = glGetUniformLocation(program, (prefix + "ambient").c_str());
    loc.diffuse       = glGetUniformLocation(program, (prefix + "diffuse").c_str());
    loc.specular      = glGetUniformLocation(program, (prefix + "specular").c_str());
    loc.constant      = glGetUniformLocation(program, (prefix + "constant").c_str());
    loc.linear        = glGetUniformLocation(program, (prefix + "linear").c_str());
    loc.quadratic     = glGetUniformLocation(program, (prefix + "quadratic").c_str());
    loc.cut_off       = glGetUniformLocation(program, (prefix + "cut_off").c_str());
    loc.outer_cut_off = glGetUniformLocation(program, (prefix + "outer_cut_off").c_str());
    return loc;
}

// Передача прожекторов в шейдер: число прожекторов и параметры каждого
void upload_spot_lights(const std::vector<SpotLight>& lights, const SpotLightLocations locs[], GLint count_loc)
{
    int n = (int)lights.size();
    if (n > MAX_SPOT_LIGHTS)
        n = MAX_SPOT_LIGHTS;
    glUniform1i(count_loc, n);
    for (int i = 0; i < n; i++)
    {
        glUniform3fv(locs[i].position, 1, glm::value_ptr(lights[i].position));
        glUniform3fv(locs[i].direction, 1, glm::value_ptr(lights[i].direction));
        glUniform3fv(locs[i].ambient, 1, glm::value_ptr(lights[i].ambient));
        glUniform3fv(locs[i].diffuse, 1, glm::value_ptr(lights[i].diffuse));
        glUniform3fv(locs[i].specular, 1, glm::value_ptr(lights[i].specular));
        glUniform1f(locs[i].constant, lights[i].constant);
        glUniform1f(locs[i].linear, lights[i].linear);
        glUniform1f(locs[i].quadratic, lights[i].quadratic);
        glUniform1f(locs[i].cut_off, lights[i].cut_off);
        glUniform1f(locs[i].outer_cut_off, lights[i].outer_cut_off);
    }
}

// Набор базовых фигур, из которых собираются все объекты сцены
struct Meshes
{
    Mesh cube;
    Mesh cylinder;
    Mesh sphere;
};

// Создание объекта из готовых массивов вершин и индексов.
// Формат вершины: x, y, z, nx, ny, nz (6 чисел).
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

// Создание куба 1x1x1 с центром в начале координат.
// 24 вершины (по 4 на грань, у каждой грани своя нормаль) и 36 индексов.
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

// Создание цилиндра: радиус 0.5, высота 1, ось вдоль Y, центр в начале координат.
// segments — число граней боковой поверхности (чем больше, тем круглее).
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

// Создание сферы: радиус 0.5, центр в начале координат.
// stacks — число параллелей (поясов), slices — число меридианов.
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

// Текущий проход отрисовки: false — непрозрачные объекты, true — прозрачные.
// Сцена рисуется в два прохода: сначала всё непрозрачное, затем стёкла поверх.
bool g_transparent_pass = false;

// Отрисовка объекта с заданной матрицей модели и материалом.
// Объект рисуется только в «своём» проходе: непрозрачный — в первом, прозрачный — во втором.
void draw_mesh(const Mesh& mesh, const glm::mat4& model, const Material& mat, const Uniforms& u)
{
    bool transparent = mat.alpha < 1.0f;
    if (transparent != g_transparent_pass)
        return;

    // Матрица нормалей: обратная и транспонированная к левой верхней части 3x3 матрицы модели
    glm::mat3 normal_matrix = glm::transpose(glm::inverse(glm::mat3(model)));

    glUniformMatrix4fv(u.model, 1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix3fv(u.normal_matrix, 1, GL_FALSE, glm::value_ptr(normal_matrix));
    glUniform3fv(u.mat_colour, 1, glm::value_ptr(mat.colour));
    glUniform1f(u.mat_specular, mat.specular);
    glUniform1f(u.mat_shininess, mat.shininess);
    glUniform3fv(u.mat_emission, 1, glm::value_ptr(mat.emission));
    glUniform1i(u.mat_has_texture, mat.texture != 0);
    if (mat.texture != 0)
    {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, mat.texture);
        glUniform2fv(u.mat_tex_scale, 1, glm::value_ptr(mat.tex_scale));
    }
    glUniform1f(u.mat_alpha, mat.alpha);

    glBindVertexArray(mesh.vao);
    if (transparent)
    {
        // Прозрачное выпуклое тело — в два приёма: сначала дальние (задние) грани, затем ближние.
        // Так внутри одного объекта смешивание всегда идёт от дальнего к ближнему.
        glCullFace(GL_FRONT);   // отсечь лицевые грани — рисуются задние
        glDrawElements(GL_TRIANGLES, mesh.index_count, GL_UNSIGNED_INT, 0);
        glCullFace(GL_BACK);    // отсечь обратные грани — рисуются лицевые
        glDrawElements(GL_TRIANGLES, mesh.index_count, GL_UNSIGNED_INT, 0);
    }
    else
    {
        glDrawElements(GL_TRIANGLES, mesh.index_count, GL_UNSIGNED_INT, 0);
    }
}

// Перегрузка для простого цвета: объект рисуется матовым материалом этого цвета
void draw_mesh(const Mesh& mesh, const glm::mat4& model, const glm::vec3& colour, const Uniforms& u)
{
    draw_mesh(mesh, model, matte(colour), u);
}

// Матрица модели для бруска: куб 1x1x1 растягивается до размера size и ставится центром в center
glm::mat4 box_model(const glm::vec3& center, const glm::vec3& size)
{
    return glm::translate(glm::mat4(1.0f), center) * glm::scale(glm::mat4(1.0f), size);
}

// Матрица модели для детали, повёрнутой вокруг своего центра:
// сначала масштаб до size, затем поворот на angle_deg вокруг оси axis, затем перенос в center
glm::mat4 rotated_model(const glm::vec3& center, const glm::vec3& axis, float angle_deg, const glm::vec3& size)
{
    return glm::translate(glm::mat4(1.0f), center)
        * glm::rotate(glm::mat4(1.0f), glm::radians(angle_deg), axis)
        * glm::scale(glm::mat4(1.0f), size);
}

// Уровни поверхностей сцены
const float ROAD_Y = 0.32f;     // верх асфальта, настила переезда и рельсов
const float GROUND_Y = 0.30f;   // верх травы: на 2 см ниже асфальта, чтобы поверхности не совпадали (z-fighting)

// Неподвижная часть сцены: трава, железнодорожное полотно, дорога, настил переезда, разметка.
// Дорога идёт вдоль оси X, пути — вдоль оси Z, переезд в начале координат.
// Трава, асфальт и верх рельсов почти на одном уровне, поэтому машина съезжает на траву без ступенек.
// Щебень и шпалы лежат в неглубокой выемке вдоль путей.
// Полотно 240 м, чтобы поезд успевал подъехать издалека и уехать целиком.
void draw_static_scene(const Mesh& cube, const Textures& tex, const Uniforms& u)
{
    // Текстуры повторяются каждые N метров; без файла текстуры — запасной цвет
    const Material GRASS = textured(tex.grass, 4.0f, glm::vec3(0.16f, 0.26f, 0.15f));
    const Material BALLAST = textured(tex.gravel, 1.5f, glm::vec3(0.42f, 0.40f, 0.37f));
    const Material SLEEPER = textured(tex.wood, 1.5f, glm::vec3(0.30f, 0.22f, 0.16f));
    const Material RAIL = glossy(glm::vec3(0.60f, 0.60f, 0.63f), 0.8f, 32.0f);
    const Material ASPHALT = textured(tex.asphalt, 3.0f, glm::vec3(0.22f, 0.22f, 0.24f));
    const Material DECK = textured(tex.deck, 2.0f, glm::vec3(0.14f, 0.14f, 0.15f));
    const glm::vec3 MARKING(0.85f, 0.85f, 0.85f);

    // Трава 240 x 240 м с верхом на уровне GROUND_Y: две половины по обе стороны от путей,
    // между ними выемка шириной 3.6 м (|x| < 1.8), в которой лежат щебень и шпалы
    draw_mesh(cube, box_model(glm::vec3(-60.9f, (GROUND_Y - 0.1f) / 2.0f, 0.0f), glm::vec3(118.2f, GROUND_Y + 0.1f, 240.0f)), GRASS, u);
    draw_mesh(cube, box_model(glm::vec3( 60.9f, (GROUND_Y - 0.1f) / 2.0f, 0.0f), glm::vec3(118.2f, GROUND_Y + 0.1f, 240.0f)), GRASS, u);

    // Щебёночный балласт на дне выемки
    draw_mesh(cube, box_model(glm::vec3(0.0f, 0.05f, 0.0f), glm::vec3(3.6f, 0.1f, 240.0f)), BALLAST, u);

    // Шпалы с шагом 0.6 м; под настилом переезда (|z| < 3.5 м) не рисуются
    for (int i = 0; i < 400; i++)
    {
        float z = -119.7f + i * 0.6f;
        if (fabs(z) < 3.5f + 0.11f)
            continue;
        draw_mesh(cube, box_model(glm::vec3(0.0f, 0.12f, z), glm::vec3(2.7f, 0.12f, 0.22f)), SLEEPER, u);
    }

    // Рельсы: колея 1520 мм между внутренними гранями, верх на высоте 0.32 м
    draw_mesh(cube, box_model(glm::vec3(-0.795f, 0.25f, 0.0f), glm::vec3(0.07f, 0.14f, 240.0f)), RAIL, u);
    draw_mesh(cube, box_model(glm::vec3(0.795f, 0.25f, 0.0f), glm::vec3(0.07f, 0.14f, 240.0f)), RAIL, u);

    // Дорога на насыпи 0.32 м: два участка по обе стороны от путей, от 2.2 до 120 м
    draw_mesh(cube, box_model(glm::vec3(-61.1f, 0.16f, 0.0f), glm::vec3(117.8f, 0.32f, 7.0f)), ASPHALT, u);
    draw_mesh(cube, box_model(glm::vec3(61.1f, 0.16f, 0.0f), glm::vec3(117.8f, 0.32f, 7.0f)), ASPHALT, u);

    // Плиты настила переезда; между плитами и рельсами щели по 3 см
    draw_mesh(cube, box_model(glm::vec3(-1.53f, 0.16f, 0.0f), glm::vec3(1.34f, 0.32f, 7.0f)), DECK, u);
    draw_mesh(cube, box_model(glm::vec3(0.0f, 0.16f, 0.0f), glm::vec3(1.46f, 0.32f, 7.0f)), DECK, u);
    draw_mesh(cube, box_model(glm::vec3(1.53f, 0.16f, 0.0f), glm::vec3(1.34f, 0.32f, 7.0f)), DECK, u);

    // Прерывистая осевая линия: штрихи 2 м через 2 м, на переезде не рисуется
    for (int i = 0; i < 60; i++)
    {
        float x = -119.0f + i * 4.0f;
        if (fabs(x) < 3.2f)
            continue;
        draw_mesh(cube, box_model(glm::vec3(x, 0.325f, 0.0f), glm::vec3(2.0f, 0.01f, 0.12f)), MARKING, u);
    }

    // Сплошные линии по краям проезжей части
    for (int side = -1; side <= 1; side += 2)
    {
        draw_mesh(cube, box_model(glm::vec3(-61.2f, 0.325f, side * 3.3f), glm::vec3(117.6f, 0.01f, 0.12f)), MARKING, u);
        draw_mesh(cube, box_model(glm::vec3(61.2f, 0.325f, side * 3.3f), glm::vec3(117.6f, 0.01f, 0.12f)), MARKING, u);
    }
}

// Уличный фонарь. Части заданы относительно корня: основание фонаря в точке (0, 0, 0),
// столб вдоль оси Y, кронштейн вдоль оси +X. root ставит фонарь в мир.
void draw_street_lamp(const glm::mat4& root, const Meshes& m, const Uniforms& u)
{
    const Material METAL = glossy(glm::vec3(0.35f, 0.37f, 0.40f), 0.4f, 32.0f);
    const Material LENS = glowing(glm::vec3(0.95f, 0.90f, 0.75f), glm::vec3(1.0f, 0.9f, 0.65f));

    // Основание: невысокий широкий цилиндр
    draw_mesh(m.cylinder, root * box_model(glm::vec3(0.0f, 0.2f, 0.0f), glm::vec3(0.3f, 0.4f, 0.3f)), METAL, u);
    // Столб: от 0.4 до 6.0 м
    draw_mesh(m.cylinder, root * box_model(glm::vec3(0.0f, 3.2f, 0.0f), glm::vec3(0.16f, 5.6f, 0.16f)), METAL, u);
    // Кронштейн: от столба на 1.6 м в сторону +X
    draw_mesh(m.cube, root * box_model(glm::vec3(0.8f, 6.0f, 0.0f), glm::vec3(1.6f, 0.1f, 0.1f)), METAL, u);
    // Корпус светильника на конце кронштейна
    draw_mesh(m.cylinder, root * box_model(glm::vec3(1.5f, 5.85f, 0.0f), glm::vec3(0.5f, 0.2f, 0.5f)), METAL, u);
    // Рассеиватель под корпусом: сплюснутая сфера
    draw_mesh(m.sphere, root * box_model(glm::vec3(1.5f, 5.75f, 0.0f), glm::vec3(0.44f, 0.16f, 0.44f)), LENS, u);
}

// Шлагбаум. Корень — основание тумбы в точке (0, 0, 0); стрела вдоль оси +Z.
// open_deg — угол подъёма стрелы: 0 — закрыт (горизонтально), 80 — открыт.
void draw_barrier(const glm::mat4& root, float open_deg, const Meshes& m, const Uniforms& u)
{
    const glm::vec3 HOUSING(0.80f, 0.80f, 0.78f);
    const glm::vec3 DARK(0.25f, 0.25f, 0.27f);
    const glm::vec3 RED(0.80f, 0.12f, 0.10f);
    const glm::vec3 WHITE(0.92f, 0.92f, 0.92f);

    // Тумба привода
    draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 0.6f, 0.0f), glm::vec3(0.45f, 1.2f, 0.45f)), HOUSING, u);

    // Шарнир сбоку от тумбы на высоте 1 м; поворот вокруг оси X.
    // Положительный угол вокруг X опускает конец +Z, поэтому для подъёма угол отрицательный.
    glm::mat4 pivot = root
        * glm::translate(glm::mat4(1.0f), glm::vec3(0.3f, 1.0f, 0.0f))
        * glm::rotate(glm::mat4(1.0f), glm::radians(-open_deg), glm::vec3(1.0f, 0.0f, 0.0f));

    // Ось шарнира, соединяющая стрелу с тумбой
    draw_mesh(m.cube, pivot * box_model(glm::vec3(-0.06f, 0.0f, 0.0f), glm::vec3(0.2f, 0.12f, 0.12f)), DARK, u);

    // Стрела: 8 полос по 0.5 м, красные и белые через одну, от 0.15 до 4.15 м от шарнира
    for (int i = 0; i < 8; i++)
    {
        glm::vec3 colour = (i % 2 == 0) ? RED : WHITE;
        draw_mesh(m.cube, pivot * box_model(glm::vec3(0.0f, 0.0f, 0.4f + i * 0.5f), glm::vec3(0.1f, 0.1f, 0.5f)), colour, u);
    }

    // Противовес с другой стороны от шарнира
    draw_mesh(m.cube, pivot * box_model(glm::vec3(0.0f, 0.0f, -0.45f), glm::vec3(0.14f, 0.25f, 0.5f)), DARK, u);

    // Красный фонарик на конце стрелы
    draw_mesh(m.sphere, pivot * box_model(glm::vec3(0.0f, 0.09f, 4.05f), glm::vec3(0.1f, 0.08f, 0.1f)), RED, u);
}

// Светофор переезда (по образцу ГОСТ Р 52282) со знаком 1.3.1 «Однопутная железная дорога».
// Корень — основание столба; лицо светофора смотрит по локальной оси +Z.
// lit: -1 — оба фонаря погашены, 0 — горит левый, 1 — горит правый.
void draw_signal(const glm::mat4& root, int lit, const Meshes& m, const Uniforms& u)
{
    const glm::vec3 GREY(0.72f, 0.72f, 0.72f);
    const glm::vec3 BLACK(0.06f, 0.06f, 0.06f);
    const Material RED_ON = glowing(glm::vec3(1.0f, 0.15f, 0.10f), glm::vec3(1.0f, 0.1f, 0.05f));
    const Material RED_OFF = glossy(glm::vec3(0.25f, 0.03f, 0.03f), 0.5f, 64.0f);
    const glm::vec3 SIGN_RED(0.85f, 0.10f, 0.10f);
    const glm::vec3 WHITE(0.95f, 0.95f, 0.95f);
    const glm::vec3 AXIS_X(1.0f, 0.0f, 0.0f);
    const glm::vec3 AXIS_Z(0.0f, 0.0f, 1.0f);

    // Столб высотой 3.3 м и опорная плита
    draw_mesh(m.cylinder, root * box_model(glm::vec3(0.0f, 1.65f, 0.0f), glm::vec3(0.12f, 3.3f, 0.12f)), GREY, u);
    draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 0.02f, 0.0f), glm::vec3(0.3f, 0.04f, 0.3f)), GREY, u);

    // Релейная коробка на верху столба между фонарями
    draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 3.25f, 0.0f), glm::vec3(0.22f, 0.55f, 0.14f)), GREY, u);

    // Кронштейн: горизонтальная перекладина под фонарями
    draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 2.95f, 0.0f), glm::vec3(1.0f, 0.05f, 0.05f)), GREY, u);

    for (int side = 0; side < 2; side++)
    {
        float x = (side == 0) ? -0.45f : 0.45f;
        Material lens = (lit == side) ? RED_ON : RED_OFF;

        // Вертикальная стойка кронштейна от перекладины до фонаря
        draw_mesh(m.cube, root * box_model(glm::vec3(x, 3.03f, 0.0f), glm::vec3(0.05f, 0.16f, 0.05f)), GREY, u);
        // Корпус фонаря: чёрный диск, ось вдоль +Z
        draw_mesh(m.cylinder, root * rotated_model(glm::vec3(x, 3.32f, 0.0f), AXIS_X, 90.0f, glm::vec3(0.46f, 0.10f, 0.46f)), BLACK, u);
        // Линза перед корпусом
        draw_mesh(m.cylinder, root * rotated_model(glm::vec3(x, 3.32f, 0.07f), AXIS_X, 90.0f, glm::vec3(0.30f, 0.04f, 0.30f)), lens, u);
        // Козырёк над линзой
        draw_mesh(m.cube, root * box_model(glm::vec3(x, 3.50f, 0.14f), glm::vec3(0.32f, 0.03f, 0.18f)), BLACK, u);
    }

    // Знак 1.3.1 под фонарями: две доски крест-накрест под углом +-45 градусов к горизонту.
    // Каждая доска — красный слой и поверх него более узкий белый, так получается красная кайма.
    const glm::vec3 SIGN_CENTER(0.0f, 2.25f, 0.0f);
    for (int k = 0; k < 2; k++)
    {
        float angle = (k == 0) ? 45.0f : -45.0f;
        draw_mesh(m.cube, root * rotated_model(SIGN_CENTER + glm::vec3(0.0f, 0.0f, 0.08f), AXIS_Z, angle, glm::vec3(1.25f, 0.24f, 0.02f)), SIGN_RED, u);
        draw_mesh(m.cube, root * rotated_model(SIGN_CENTER + glm::vec3(0.0f, 0.0f, 0.10f), AXIS_Z, angle, glm::vec3(1.13f, 0.12f, 0.02f)), WHITE, u);
    }
}

// Будка дежурного по переезду. Корень — центр основания; окно на передней стене (локальная +Z).
void draw_booth(const glm::mat4& root, const Meshes& m, const Textures& tex, const Uniforms& u)
{
    const glm::vec3 CONCRETE(0.50f, 0.50f, 0.50f);
    // Текстура кирпича 2:1 (1024 x 512): 15 рядов кладки на 1.1 м высоты, 2.2 м по ширине
    const Material WALL = textured(tex.bricks, glm::vec2(2.2f, 1.1f), glm::vec3(0.62f, 0.55f, 0.45f));
    const glm::vec3 ROOF(0.25f, 0.20f, 0.18f);
    const glm::vec3 DOOR(0.35f, 0.25f, 0.18f);
    const Material WINDOW = glowing(glm::vec3(0.9f, 0.75f, 0.45f), glm::vec3(0.6f, 0.45f, 0.2f));   // в будке горит свет

    // Фундамент
    draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 0.1f, 0.0f), glm::vec3(2.8f, 0.2f, 2.8f)), CONCRETE, u);
    // Стены: от 0.2 до 2.6 м
    draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 1.4f, 0.0f), glm::vec3(2.6f, 2.4f, 2.6f)), WALL, u);
    // Крыша со свесом 0.3 м
    draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 2.7f, 0.0f), glm::vec3(3.2f, 0.2f, 3.2f)), ROOF, u);
    // Окно на переезд (позже станет прозрачным стеклом) и подоконник
    draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 1.6f, 1.31f), glm::vec3(1.4f, 0.9f, 0.05f)), WINDOW, u);
    draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 1.12f, 1.36f), glm::vec3(1.5f, 0.06f, 0.12f)), CONCRETE, u);
    // Дверь на боковой стене (локальная +X)
    draw_mesh(m.cube, root * box_model(glm::vec3(1.31f, 1.2f, 0.3f), glm::vec3(0.05f, 2.0f, 0.9f)), DOOR, u);
}

// Легковой автомобиль. Корень — точка на дороге под центром машины; перед смотрит по локальной +X.
// steer_deg — угол поворота передних колёс (влево положительный),
// spin_deg — угол проворота колёс при качении,
// body_colour — цвет кузова.
void draw_car(const glm::mat4& root, float steer_deg, float spin_deg, const glm::vec3& body_colour,
    const Meshes& m, const Uniforms& u)
{
    const Material paint = glossy(body_colour, 0.6f, 64.0f);   // глянцевая краска кузова
    const glm::vec3 DARK(0.08f, 0.08f, 0.09f);
    const Material GLASS = glass(glm::vec3(0.45f, 0.60f, 0.70f), 0.3f);    // прозрачные стёкла салона
    const glm::vec3 SEAT(0.15f, 0.12f, 0.10f);
    const Material HEAD = glowing(glm::vec3(0.95f, 0.92f, 0.80f), glm::vec3(1.0f, 0.95f, 0.8f));
    const Material TAIL = glowing(glm::vec3(0.70f, 0.05f, 0.05f), glm::vec3(0.35f, 0.0f, 0.0f));
    const glm::vec3 PLATE(0.92f, 0.92f, 0.92f);
    const glm::vec3 TYRE(0.06f, 0.06f, 0.06f);
    const Material RIM = glossy(glm::vec3(0.60f, 0.60f, 0.62f), 0.7f, 32.0f);
    const glm::vec3 AXIS_X(1.0f, 0.0f, 0.0f);
    const glm::vec3 AXIS_Y(0.0f, 1.0f, 0.0f);
    const glm::vec3 AXIS_Z(0.0f, 0.0f, 1.0f);

    // Нижняя часть кузова с колёсными арками: от 0.3 до 0.95 м над дорогой.
    // Середина между осями и свесы — на всю высоту, над колёсами — только крылья (выше 0.70 м).
    draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 0.625f, 0.0f), glm::vec3(2.0f, 0.65f, 1.8f)), paint, u);  // середина
    draw_mesh(m.cube, root * box_model(glm::vec3(1.9f, 0.625f, 0.0f), glm::vec3(0.4f, 0.65f, 1.8f)), paint, u);  // передний свес
    draw_mesh(m.cube, root * box_model(glm::vec3(-1.9f, 0.625f, 0.0f), glm::vec3(0.4f, 0.65f, 1.8f)), paint, u);  // задний свес
    for (int k = -1; k <= 1; k += 2)
    {
        float x = k * 1.35f;   // над передней (k = 1) и задней (k = -1) осью
        // Крыло над колёсами
        draw_mesh(m.cube, root * box_model(glm::vec3(x, 0.825f, 0.0f), glm::vec3(0.7f, 0.25f, 1.8f)), paint, u);
        // Тёмная колёсная ниша между колёсами одной оси
        draw_mesh(m.cube, root * box_model(glm::vec3(x, 0.5f, 0.0f), glm::vec3(0.7f, 0.4f, 1.0f)), DARK, u);
    }

    // Салон: крыша и четыре стойки (непрозрачные)
    draw_mesh(m.cube, root * box_model(glm::vec3(-0.2f, 1.42f, 0.0f), glm::vec3(2.0f, 0.06f, 1.6f)), paint, u);
    for (int i = 0; i < 4; i++)
    {
        float x = (i < 2) ? 0.75f : -1.15f;
        float z = (i % 2 == 0) ? 0.76f : -0.76f;
        draw_mesh(m.cube, root * box_model(glm::vec3(x, 1.185f, z), glm::vec3(0.08f, 0.47f, 0.08f)), paint, u);
    }

    // Сиденья внутри салона (будут видны, когда стёкла станут прозрачными)
    for (int side = -1; side <= 1; side += 2)
    {
        draw_mesh(m.cube, root * box_model(glm::vec3(0.25f, 1.05f, side * 0.4f), glm::vec3(0.5f, 0.2f, 0.5f)), SEAT, u);
        draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 1.2f, side * 0.4f), glm::vec3(0.12f, 0.45f, 0.5f)), SEAT, u);
    }
    draw_mesh(m.cube, root * box_model(glm::vec3(-0.8f, 1.15f, 0.0f), glm::vec3(0.12f, 0.4f, 1.3f)), SEAT, u);

    // Стёкла салона одним блоком (на этапе 5 станут прозрачными)
    draw_mesh(m.cube, root * box_model(glm::vec3(-0.2f, 1.185f, 0.0f), glm::vec3(1.9f, 0.47f, 1.52f)), GLASS, u);

    // Бамперы, решётка радиатора, номерные знаки
    draw_mesh(m.cube, root * box_model(glm::vec3(2.12f, 0.45f, 0.0f), glm::vec3(0.08f, 0.18f, 1.84f)), DARK, u);
    draw_mesh(m.cube, root * box_model(glm::vec3(-2.12f, 0.45f, 0.0f), glm::vec3(0.08f, 0.18f, 1.84f)), DARK, u);
    draw_mesh(m.cube, root * box_model(glm::vec3(2.11f, 0.72f, 0.0f), glm::vec3(0.03f, 0.16f, 0.7f)), DARK, u);
    draw_mesh(m.cube, root * box_model(glm::vec3(2.17f, 0.45f, 0.0f), glm::vec3(0.02f, 0.11f, 0.52f)), PLATE, u);
    draw_mesh(m.cube, root * box_model(glm::vec3(-2.17f, 0.45f, 0.0f), glm::vec3(0.02f, 0.11f, 0.52f)), PLATE, u);

    // Фары спереди и стоп-сигналы сзади
    for (int side = -1; side <= 1; side += 2)
    {
        draw_mesh(m.cube, root * box_model(glm::vec3(2.11f, 0.75f, side * 0.62f), glm::vec3(0.04f, 0.14f, 0.36f)), HEAD, u);
        draw_mesh(m.cube, root * box_model(glm::vec3(-2.11f, 0.78f, side * 0.65f), glm::vec3(0.04f, 0.12f, 0.30f)), TAIL, u);
    }

    // Колёса: оси на +-1.35 м от центра, колея +-0.8 м, радиус 0.32 м
    for (int i = 0; i < 4; i++)
    {
        bool front = (i < 2);
        float x = front ? 1.35f : -1.35f;
        float z = (i % 2 == 0) ? 0.8f : -0.8f;
        float outer = (z > 0.0f) ? 1.0f : -1.0f;   // наружная сторона колеса

        // Руль (только передние) поворачивает уже вращающееся колесо, поэтому стоит левее вращения.
        // Качение вперёд (+X) — поворот вокруг оси Z на отрицательный угол.
        glm::mat4 wheel = root
            * glm::translate(glm::mat4(1.0f), glm::vec3(x, 0.32f, z))
            * glm::rotate(glm::mat4(1.0f), glm::radians(front ? steer_deg : 0.0f), AXIS_Y)
            * glm::rotate(glm::mat4(1.0f), glm::radians(-spin_deg), AXIS_Z);

        // Шина: цилиндр, положенный осью вдоль Z
        draw_mesh(m.cylinder, wheel * rotated_model(glm::vec3(0.0f), AXIS_X, 90.0f, glm::vec3(0.64f, 0.22f, 0.64f)), TYRE, u);
        // Диск с наружной стороны
        draw_mesh(m.cylinder, wheel * rotated_model(glm::vec3(0.0f, 0.0f, outer * 0.115f), AXIS_X, 90.0f, glm::vec3(0.36f, 0.02f, 0.36f)), RIM, u);
        // Тёмная планка на диске, по ней видно вращение
        draw_mesh(m.cube, wheel * box_model(glm::vec3(0.0f, 0.0f, outer * 0.127f), glm::vec3(0.3f, 0.05f, 0.01f)), DARK, u);
    }
}

// Цвета подвижного состава
const glm::vec3 TRAIN_DARK(0.12f, 0.12f, 0.13f);
const glm::vec3 TRAIN_WHEEL(0.28f, 0.24f, 0.21f);

// Тележка: рама и две колёсные пары. Корень — центр тележки на уровне верха рельсов.
// spin_deg — угол проворота колёс; движение вперёд (+Z) — положительный поворот вокруг X.
void draw_bogie(const glm::mat4& root, float spin_deg, const Meshes& m, const Uniforms& u)
{
    const glm::vec3 AXIS_X(1.0f, 0.0f, 0.0f);
    const glm::vec3 AXIS_Z(0.0f, 0.0f, 1.0f);

    // Боковины рамы снаружи колёс и поперечная балка
    draw_mesh(m.cube, root * box_model(glm::vec3(-1.0f, 0.55f, 0.0f), glm::vec3(0.12f, 0.35f, 3.0f)), TRAIN_DARK, u);
    draw_mesh(m.cube, root * box_model(glm::vec3(1.0f, 0.55f, 0.0f), glm::vec3(0.12f, 0.35f, 3.0f)), TRAIN_DARK, u);
    draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 0.9f, 0.0f), glm::vec3(2.0f, 0.2f, 0.4f)), TRAIN_DARK, u);

    // Колёсные пары через 2.4 м; центр колеса на 0.5 м над рельсом (диаметр 1 м)
    for (int k = -1; k <= 1; k += 2)
    {
        glm::mat4 wheelset = root
            * glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.5f, k * 1.2f))
            * glm::rotate(glm::mat4(1.0f), glm::radians(spin_deg), AXIS_X);

        // Ось: цилиндр, положенный поперёк пути (поворот на 90 градусов вокруг Z)
        draw_mesh(m.cylinder, wheelset * rotated_model(glm::vec3(0.0f), AXIS_Z, 90.0f, glm::vec3(0.16f, 1.9f, 0.16f)), TRAIN_DARK, u);
        for (int side = -1; side <= 1; side += 2)
        {
            // Колесо над рельсом
            draw_mesh(m.cylinder, wheelset * rotated_model(glm::vec3(side * 0.795f, 0.0f, 0.0f), AXIS_Z, 90.0f, glm::vec3(1.0f, 0.12f, 1.0f)), TRAIN_WHEEL, u);
            // Тёмная планка на наружной стороне колеса, по ней видно вращение
            draw_mesh(m.cube, wheelset * box_model(glm::vec3(side * 0.86f, 0.0f, 0.0f), glm::vec3(0.01f, 0.06f, 0.6f)), TRAIN_DARK, u);
        }
    }
}

// Буферы на торце: два цилиндра, положенные осью вдоль Z
void draw_buffers(const glm::mat4& root, float z, const Meshes& m, const Uniforms& u)
{
    for (int side = -1; side <= 1; side += 2)
        draw_mesh(m.cylinder, root * rotated_model(glm::vec3(side * 1.0f, 1.2f, z), glm::vec3(1.0f, 0.0f, 0.0f), 90.0f, glm::vec3(0.3f, 0.3f, 0.3f)), TRAIN_DARK, u);
}

// Тепловоз длиной 14 м. Корень — центр на уровне верха рельсов; кабина спереди (+Z).
void draw_locomotive(const glm::mat4& root, float spin_deg, const Meshes& m, const Uniforms& u)
{
    const Material BODY = glossy(glm::vec3(0.15f, 0.38f, 0.22f), 0.3f, 16.0f);
    const glm::vec3 STRIPE(0.85f, 0.70f, 0.15f);
    const Material GLASS = glass(glm::vec3(0.45f, 0.60f, 0.70f), 0.35f);   // прозрачные стёкла кабины
    const Material LIGHT = glowing(glm::vec3(0.95f, 0.92f, 0.80f), glm::vec3(1.0f, 0.95f, 0.8f));

    // Рама от 1.0 до 1.4 м
    draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 1.2f, 0.0f), glm::vec3(3.0f, 0.4f, 14.0f)), TRAIN_DARK, u);
    // Тележки
    draw_bogie(root * glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, 4.5f)), spin_deg, m, u);
    draw_bogie(root * glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, -4.5f)), spin_deg, m, u);

    // Капот (машинное отделение) и жёлтая полоса вдоль него
    draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 2.6f, -1.0f), glm::vec3(2.6f, 2.4f, 11.0f)), BODY, u);
    draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 2.0f, -1.0f), glm::vec3(2.64f, 0.2f, 11.02f)), STRIPE, u);

    // Кабина машиниста спереди и её крыша
    draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 2.85f, 5.5f), glm::vec3(3.0f, 2.9f, 3.0f)), BODY, u);
    draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 4.35f, 5.5f), glm::vec3(3.1f, 0.1f, 3.1f)), TRAIN_DARK, u);

    // Стёкла кабины: лобовое и боковые
    draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 3.5f, 7.01f), glm::vec3(2.4f, 0.7f, 0.05f)), GLASS, u);
    draw_mesh(m.cube, root * box_model(glm::vec3(-1.51f, 3.5f, 5.5f), glm::vec3(0.05f, 0.7f, 2.0f)), GLASS, u);
    draw_mesh(m.cube, root * box_model(glm::vec3(1.51f, 3.5f, 5.5f), glm::vec3(0.05f, 0.7f, 2.0f)), GLASS, u);

    // Прожектор над лобовым стеклом
    draw_mesh(m.cylinder, root * rotated_model(glm::vec3(0.0f, 3.95f, 7.03f), glm::vec3(1.0f, 0.0f, 0.0f), 90.0f, glm::vec3(0.35f, 0.08f, 0.35f)), LIGHT, u);

    // Буферы спереди и сзади
    draw_buffers(root, 7.15f, m, u);
    draw_buffers(root, -7.15f, m, u);
}

// Цистерна длиной 11 м. Корень — центр на уровне верха рельсов.
void draw_tank_car(const glm::mat4& root, float spin_deg, const Meshes& m, const Uniforms& u)
{
    const Material TANK = glossy(glm::vec3(0.08f, 0.08f, 0.09f), 0.4f, 32.0f);   // маслянистый блеск

    // Рама и тележки
    draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 1.2f, 0.0f), glm::vec3(2.8f, 0.35f, 11.0f)), TRAIN_DARK, u);
    draw_bogie(root * glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, 3.6f)), spin_deg, m, u);
    draw_bogie(root * glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, -3.6f)), spin_deg, m, u);

    // Котёл цистерны: цилиндр диаметром 2.8 м, положенный осью вдоль пути
    draw_mesh(m.cylinder, root * rotated_model(glm::vec3(0.0f, 2.75f, 0.0f), glm::vec3(1.0f, 0.0f, 0.0f), 90.0f, glm::vec3(2.8f, 10.6f, 2.8f)), TANK, u);
    // Колпак люка наверху
    draw_mesh(m.cylinder, root * box_model(glm::vec3(0.0f, 4.25f, 0.0f), glm::vec3(0.9f, 0.4f, 0.9f)), TANK, u);

    // Буферы на обоих торцах
    draw_buffers(root, 5.65f, m, u);
    draw_buffers(root, -5.65f, m, u);
}

// Поезд: тепловоз и три цистерны со сцепками, общая длина около 49 м.
// Корень — голова поезда (передний торец тепловоза) на уровне верха рельсов; состав тянется назад, к -Z.
void draw_train(const glm::mat4& root, float spin_deg, const Meshes& m, const Uniforms& u)
{
    // Тепловоз: центр на 7 м позади головы
    draw_locomotive(root * glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, -7.0f)), spin_deg, m, u);

    for (int k = 0; k < 3; k++)
    {
        // Сцепка в зазоре 0.8 м перед цистерной
        float coupler_z = -14.4f - k * 11.8f;
        draw_mesh(m.cube, root * box_model(glm::vec3(0.0f, 1.2f, coupler_z), glm::vec3(0.25f, 0.25f, 0.8f)), TRAIN_DARK, u);
        // Цистерна: центр через полвагона после сцепки
        float tank_z = -20.3f - k * 11.8f;
        draw_tank_car(root * glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, tank_z)), spin_deg, m, u);
    }
}

// Состояние управляемой машины
struct CarState
{
    float x = -15.0f;        // положение центра на дороге
    float z = 1.7f;
    float heading = 0.0f;    // курс: угол поворота вокруг Y в радианах (0 — едет в +X)
    float speed = 0.0f;      // скорость, м/с (отрицательная — задний ход)
    float steer_deg = 0.0f;  // угол поворота передних колёс, градусы (влево положительный)
    float spin_deg = 0.0f;   // угол проворота колёс
};

// Параметры движения машины
const float CAR_ACCEL = 4.0f;          // разгон, м/с^2
const float CAR_BRAKE = 6.0f;          // торможение, м/с^2
const float CAR_FRICTION = 2.0f;       // замедление накатом, м/с^2
const float CAR_MAX_SPEED = 15.0f;     // максимальная скорость вперёд, м/с (54 км/ч)
const float CAR_MAX_REVERSE = 4.0f;    // максимальная скорость назад, м/с
const float STEER_SPEED = 60.0f;       // скорость поворота руля, градусов в секунду
const float STEER_RETURN = 90.0f;      // скорость возврата руля в ноль, градусов в секунду
const float STEER_MAX = 30.0f;         // наибольший угол поворота колёс, градусы
const float WHEELBASE = 2.7f;          // колёсная база (расстояние между осями), м
const float WHEEL_RADIUS = 0.32f;      // радиус колеса, м
const float CAR_LIMIT = 115.0f;        // машина не выезжает за край травы (240 x 240 м), м

// Препятствие на земле, обведённое кругом: центр (x, z) и радиус r в метрах
struct Obstacle
{
    float x, z, r;
};

// Неподвижные препятствия: те же координаты, что у корневых матриц объектов в main
const Obstacle OBSTACLES[] = {
    { -12.0f,  4.6f, 0.25f },   // фонарь 1
    {  12.0f, -4.6f, 0.25f },   // фонарь 2
    {  -6.5f,  4.6f, 0.20f },   // светофор 1
    {   6.5f, -4.6f, 0.20f },   // светофор 2
    {  -4.5f,  4.3f, 0.35f },   // тумба шлагбаума 1
    {   4.5f, -4.3f, 0.35f },   // тумба шлагбаума 2
    {   8.5f, -9.0f, 1.60f }    // будка
};

// Машина для проверки столкновений обведена тремя кругами радиусом 0.9 м вдоль кузова
const float CAR_CIRCLE_OFFSETS[3] = { -1.4f, 0.0f, 1.4f };
const float CAR_CIRCLE_RADIUS = 0.9f;

// Пересекается ли круг (cx, cz, r) с выемкой путей вне переезда:
// полосы |x| < 1.8 м при |z| >= 3.5 м (на переезде, |z| < 3.5 м, пути закрыты настилом)
bool circle_hits_track(float cx, float cz, float r)
{
    float dx = glm::max(fabs(cx) - 1.8f, 0.0f);   // расстояние до полосы путей по X
    float dz = glm::max(3.5f - fabs(cz), 0.0f);   // расстояние до края переезда по Z
    return dx * dx + dz * dz < r * r;
}

// Зона переезда между шлагбаумами: |x| < 5 м, |z| < 3.5 м
const float ZONE_HALF_X = 5.0f;
const float ZONE_HALF_Z = 3.5f;

// Пересекается ли круг (cx, cz, r) с зоной переезда
bool circle_hits_zone(float cx, float cz, float r)
{
    float dx = glm::max(fabs(cx) - ZONE_HALF_X, 0.0f);
    float dz = glm::max(fabs(cz) - ZONE_HALF_Z, 0.0f);
    return dx * dx + dz * dz < r * r;
}

// Центр k-го круга машины: смещение вдоль направления «вперёд» (cos, -sin)
glm::vec2 car_circle_center(const CarState& car, int k)
{
    float offset = CAR_CIRCLE_OFFSETS[k];
    return glm::vec2(car.x + offset * cos(car.heading), car.z - offset * sin(car.heading));
}

// Находится ли машина (хотя бы частью) в зоне переезда
bool car_in_zone(const CarState& car)
{
    for (int k = 0; k < 3; k++)
    {
        glm::vec2 c = car_circle_center(car, k);
        if (circle_hits_zone(c.x, c.y, CAR_CIRCLE_RADIUS))
            return true;
    }
    return false;
}

// Сталкивается ли машина в своём текущем положении с препятствиями или путями.
// zone_closed — переезд закрыт, и зона между шлагбаумами тоже препятствие.
bool car_collides(const CarState& car, bool zone_closed)
{
    for (int k = 0; k < 3; k++)
    {
        glm::vec2 c = car_circle_center(car, k);
        float cx = c.x, cz = c.y;

        if (circle_hits_track(cx, cz, CAR_CIRCLE_RADIUS))
            return true;
        if (zone_closed && circle_hits_zone(cx, cz, CAR_CIRCLE_RADIUS))
            return true;
        for (const Obstacle& ob : OBSTACLES)
        {
            float dx = cx - ob.x, dz = cz - ob.z;
            float rr = CAR_CIRCLE_RADIUS + ob.r;
            if (dx * dx + dz * dz < rr * rr)   // круги пересекаются, если расстояние меньше суммы радиусов
                return true;
        }
    }
    return false;
}

// Обновление машины за время dt по клавишам W/S (газ, тормоз и задний ход) и A/D (руль).
// Движение по велосипедной модели: курс меняется на (v / L) * tan(delta) * dt.
// zone_closed — переезд закрыт, въезжать в зону между шлагбаумами нельзя.
void update_car(CarState& car, GLFWwindow* window, float dt, bool zone_closed)
{
    bool gas = glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS;
    bool brake = glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS;
    bool left = glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS;
    bool right = glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS;

    // Скорость: W — газ (при заднем ходе — тормоз), S — тормоз, после остановки — задний ход
    if (gas)
        car.speed += ((car.speed < 0.0f) ? CAR_BRAKE : CAR_ACCEL) * dt;
    else if (brake)
        car.speed -= ((car.speed > 0.0f) ? CAR_BRAKE : CAR_ACCEL) * dt;
    else if (car.speed > 0.0f)
        car.speed = glm::max(0.0f, car.speed - CAR_FRICTION * dt);   // накат до остановки
    else
        car.speed = glm::min(0.0f, car.speed + CAR_FRICTION * dt);
    car.speed = glm::clamp(car.speed, -CAR_MAX_REVERSE, CAR_MAX_SPEED);

    // Руль: A/D поворачивают, без нажатия руль возвращается в ноль
    if (left)
        car.steer_deg += STEER_SPEED * dt;
    else if (right)
        car.steer_deg -= STEER_SPEED * dt;
    else if (car.steer_deg > 0.0f)
        car.steer_deg = glm::max(0.0f, car.steer_deg - STEER_RETURN * dt);
    else
        car.steer_deg = glm::min(0.0f, car.steer_deg + STEER_RETURN * dt);
    car.steer_deg = glm::clamp(car.steer_deg, -STEER_MAX, STEER_MAX);

    // Велосипедная модель: поворот курса и движение в направлении, куда смотрит машина.
    // rotate(heading, Y) переводит «вперёд» (+X) в (cos, 0, -sin), отсюда минус у z.
    CarState before = car;
    car.heading += car.speed / WHEELBASE * tan(glm::radians(car.steer_deg)) * dt;
    car.x += car.speed * cos(car.heading) * dt;
    car.z -= car.speed * sin(car.heading) * dt;

    // Столкновение: машина остаётся на прежнем месте и останавливается
    if (car_collides(car, zone_closed))
    {
        car.x = before.x;
        car.z = before.z;
        car.heading = before.heading;
        car.speed = 0.0f;
    }

    // Машина может съезжать на траву, но не выезжает за край сцены: там останавливается
    if (fabs(car.x) > CAR_LIMIT || fabs(car.z) > CAR_LIMIT)
    {
        car.x = glm::clamp(car.x, -CAR_LIMIT, CAR_LIMIT);
        car.z = glm::clamp(car.z, -CAR_LIMIT, CAR_LIMIT);
        car.speed = 0.0f;
    }

    // Вращение колёс: угол = пройденный путь / радиус колеса
    car.spin_deg += glm::degrees(car.speed * dt / WHEEL_RADIUS);
}

// ---------- Автомат переезда ----------

// Состояния переезда
enum class CrossingState { Free, Closing, Train, Opening };

// Параметры переезда и поезда
const float FREE_TIME = 20.0f;          // сколько переезд свободен до следующего поезда, с
const float BARRIER_TIME = 3.0f;        // время опускания и подъёма стрелы, с
const float BARRIER_OPEN_DEG = 80.0f;   // угол поднятой стрелы, градусы
const float TRAIN_SPEED = 15.0f;        // скорость поезда, м/с (54 км/ч)
const float TRAIN_LENGTH = 49.4f;       // длина состава от головы до хвоста, м
const float TRAIN_START_Z = -60.0f;     // где появляется голова поезда
const float TRAIN_END_Z = 119.0f;       // где поезд исчезает (голова у конца рельсов)
const float TRAIN_WHEEL_RADIUS = 0.5f;  // радиус колеса поезда, м
const float BLINK_RATE = 2.0f;          // смен фонарей светофора в секунду

// Состояние переезда и поезда
struct Crossing
{
    CrossingState state = CrossingState::Free;
    float state_time = 0.0f;                  // сколько секунд прошло в текущем состоянии
    float barrier_deg = BARRIER_OPEN_DEG;     // текущий угол подъёма стрел
    int lit = -1;                             // горящий фонарь светофоров: -1 — оба погашены
    bool call_requested = false;              // вызов поезда клавишей T
    bool train_active = false;                // поезд на сцене
    float train_z = TRAIN_START_Z;            // положение головы поезда по Z
    float train_spin_deg = 0.0f;              // угол проворота колёс поезда
};

// Название состояния для заголовка окна
const char* crossing_state_name(CrossingState s)
{
    switch (s)
    {
    case CrossingState::Free:    return "Free";
    case CrossingState::Closing: return "Closing";
    case CrossingState::Train:   return "Train";
    default:                     return "Opening";
    }
}

// Обновление автомата переезда за время dt.
// anim_time — время анимации (для мигания), car_in_zone — машина стоит в зоне переезда.
void update_crossing(Crossing& cr, float dt, float anim_time, bool car_in_zone)
{
    cr.state_time += dt;

    switch (cr.state)
    {
    case CrossingState::Free:
        // Стрелы подняты, сигналы погашены. Закрываться можно, только если в зоне нет машины.
        cr.barrier_deg = BARRIER_OPEN_DEG;
        cr.lit = -1;
        if ((cr.state_time >= FREE_TIME || cr.call_requested) && !car_in_zone)
        {
            cr.state = CrossingState::Closing;
            cr.state_time = 0.0f;
            cr.call_requested = false;
        }
        break;

    case CrossingState::Closing:
    {
        // Стрелы плавно опускаются: линейная интерполяция угла по прогрессу 0..1
        float progress = glm::min(cr.state_time / BARRIER_TIME, 1.0f);
        cr.barrier_deg = BARRIER_OPEN_DEG + (0.0f - BARRIER_OPEN_DEG) * progress;
        if (cr.state_time >= BARRIER_TIME)
        {
            // Стрелы опущены — появляется поезд
            cr.state = CrossingState::Train;
            cr.state_time = 0.0f;
            cr.train_active = true;
            cr.train_z = TRAIN_START_Z;
        }
        break;
    }

    case CrossingState::Train:
        // Переход по условию, а не по времени: хвост поезда уехал за переезд
        cr.barrier_deg = 0.0f;
        if (cr.train_z - TRAIN_LENGTH > ZONE_HALF_Z + 1.0f)
        {
            cr.state = CrossingState::Opening;
            cr.state_time = 0.0f;
        }
        break;

    case CrossingState::Opening:
    {
        // Стрелы плавно поднимаются, сигналы погашены
        float progress = glm::min(cr.state_time / BARRIER_TIME, 1.0f);
        cr.barrier_deg = 0.0f + (BARRIER_OPEN_DEG - 0.0f) * progress;
        if (cr.state_time >= BARRIER_TIME)
        {
            cr.state = CrossingState::Free;
            cr.state_time = 0.0f;
        }
        break;
    }
    }

    // Сигналы мигают поочерёдно, пока переезд закрывается и пока идёт поезд
    if (cr.state == CrossingState::Closing || cr.state == CrossingState::Train)
        cr.lit = (int)(anim_time * BLINK_RATE) % 2;
    else
        cr.lit = -1;

    // Поезд едет независимо от автомата, пока не дойдёт до конца рельсов
    if (cr.train_active)
    {
        cr.train_z += TRAIN_SPEED * dt;
        cr.train_spin_deg += glm::degrees(TRAIN_SPEED * dt / TRAIN_WHEEL_RADIUS);
        if (cr.train_z > TRAIN_END_Z)
            cr.train_active = false;
    }
}

// События клавиш, обрабатываемые в главном цикле
bool g_call_train = false;   // нажата T — вызвать поезд
bool g_paused = false;       // пробел — пауза анимации

// Обработка одиночных нажатий: Esc — выход, T — вызов поезда, пробел — пауза
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    if (action != GLFW_PRESS)
        return;
    if (key == GLFW_KEY_ESCAPE)
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    if (key == GLFW_KEY_T)
        g_call_train = true;
    if (key == GLFW_KEY_SPACE)
        g_paused = !g_paused;
}

// Подгонка области вывода под новый размер окна
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

int main()
{
    // Инициализация GLFW
    if (!glfwInit())
    {
        fprintf(stderr, "ERROR: could not start GLFW3\n");
        return 1;
    }

    // Создание окна
    GLFWwindow* window = glfwCreateWindow(1280, 720, "Railway crossing", NULL, NULL);
    if (!window)
    {
        fprintf(stderr, "ERROR: could not open window with GLFW3\n");
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSetKeyCallback(window, key_callback);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    // Загрузка функций OpenGL через GLEW
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK)
    {
        fprintf(stderr, "ERROR: could not start GLEW\n");
        glfwTerminate();
        return 1;
    }

    GLuint program = create_program("shaders/scene.vert", "shaders/scene.frag");
    if (program == 0)
    {
        glfwTerminate();
        return 1;
    }

    printf("Renderer: %s\n", glGetString(GL_RENDERER));
    printf("OpenGL version supported %s\n", glGetString(GL_VERSION));

    // Базовые фигуры сцены
    Meshes meshes;
    meshes.cube = create_cube();
    meshes.cylinder = create_cylinder(32);
    meshes.sphere = create_sphere(16, 32);

    // Текстуры неподвижной части сцены: материалы ambientCG (лицензия CC0), папка textures рядом с проектом
    Textures textures;
    textures.grass = load_texture("textures/Grass005_1K-JPG_Color.jpg");
    textures.asphalt = load_texture("textures/Road012A_1K-JPG_Color.jpg");
    textures.gravel = load_texture("textures/Gravel022_1K-JPG_Color.jpg");
    textures.wood = load_texture("textures/Wood051_1K-JPG_Color.jpg");
    textures.deck = load_texture("textures/Concrete032_1K-JPG_Color.jpg");
    textures.bricks = load_texture("textures/Bricks085_1K-JPG_Color.jpg");

    // Адреса uniform-переменных шейдера
    GLint view_loc = glGetUniformLocation(program, "view");
    GLint proj_loc = glGetUniformLocation(program, "proj");
    Uniforms u;
    u.model = glGetUniformLocation(program, "model");
    u.normal_matrix = glGetUniformLocation(program, "normal_matrix");
    u.mat_colour = glGetUniformLocation(program, "material.colour");
    u.mat_specular = glGetUniformLocation(program, "material.specular");
    u.mat_shininess = glGetUniformLocation(program, "material.shininess");
    u.mat_emission = glGetUniformLocation(program, "material.emission");
    u.mat_has_texture = glGetUniformLocation(program, "material.has_texture");
    u.mat_tex_scale = glGetUniformLocation(program, "material.tex_scale");
    u.mat_alpha = glGetUniformLocation(program, "material.alpha");

    // Смешивание для прозрачных объектов: итог = цвет * alpha + цвет_за_объектом * (1 - alpha).
    // Само смешивание включается только на время прозрачного прохода.
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    GLint view_pos_loc = glGetUniformLocation(program, "view_pos");

    // Адреса массива точечных источников: запрашиваются один раз, а не в каждом кадре
    PointLightLocations point_light_locs[MAX_POINT_LIGHTS];
    for (int i = 0; i < MAX_POINT_LIGHTS; i++)
        point_light_locs[i] = get_point_light_locations(program, i);
    GLint num_point_lights_loc = glGetUniformLocation(program, "num_point_lights");

    // Адреса массива прожекторов
    SpotLightLocations spot_light_locs[MAX_SPOT_LIGHTS];
    for (int i = 0; i < MAX_SPOT_LIGHTS; i++)
        spot_light_locs[i] = get_spot_light_locations(program, i);
    GLint num_spot_lights_loc = glGetUniformLocation(program, "num_spot_lights");

    // Направленный свет вечернего неба: параметры постоянные, задаются один раз
    glUseProgram(program);
    glUniform1i(glGetUniformLocation(program, "diffuse_map"), 0);   // текстура берётся из блока 0
    glUniform3f(glGetUniformLocation(program, "dir_light.direction"), -0.5f, -0.8f, -0.3f);
    glUniform3f(glGetUniformLocation(program, "dir_light.ambient"), 0.12f, 0.13f, 0.18f);
    glUniform3f(glGetUniformLocation(program, "dir_light.diffuse"), 0.35f, 0.40f, 0.55f);
    glUniform3f(glGetUniformLocation(program, "dir_light.specular"), 0.40f, 0.45f, 0.60f);


    // Орбитальная камера: угол на круге, радиус круга, высота над землёй
    float cam_angle = 0.8f;                       // радианы
    float cam_radius = 20.0f;                     // метры
    const float cam_height = 8.0f;                // метры
    const glm::vec3 cam_target(0.0f, 0.3f, 0.0f); // центр переезда
    const float CAM_TURN_SPEED = 1.2f;            // радиан в секунду
    const float CAM_ZOOM_SPEED = 10.0f;           // метров в секунду

    glEnable(GL_DEPTH_TEST);
    glClearColor(0.10f, 0.12f, 0.20f, 1.0f);   // вечерний тёмно-синий фон

    // Управляемая машина: стоит на своей полосе перед переездом
    CarState car;

    // Переезд и поезд
    Crossing crossing;
    float anim_time = 0.0f;   // время анимации: не идёт во время паузы
    CrossingState shown_state = CrossingState::Opening;   // состояние в заголовке окна
    bool shown_paused = true;

    double last_time = glfwGetTime();

    // Главный цикл
    while (!glfwWindowShouldClose(window))
    {
        // Время, прошедшее с прошлого кадра
        double now = glfwGetTime();
        float dt = float(now - last_time);
        last_time = now;

        // Управление камерой: клавиша работает, пока зажата
        if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)  cam_angle -= CAM_TURN_SPEED * dt;
        if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) cam_angle += CAM_TURN_SPEED * dt;
        if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)    cam_radius -= CAM_ZOOM_SPEED * dt;
        if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)  cam_radius += CAM_ZOOM_SPEED * dt;
        cam_radius = glm::clamp(cam_radius, 5.0f, 60.0f);

        // Управление машиной: W/S — газ и тормоз (задний ход), A/D — руль.
        // Пока переезд не свободен, зона между шлагбаумами для машины закрыта.
        bool zone_closed = crossing.state != CrossingState::Free;
        update_car(car, window, dt, zone_closed);

        // Анимация: на паузе время анимации стоит, автомат и поезд замирают
        float anim_dt = g_paused ? 0.0f : dt;
        anim_time += anim_dt;
        if (g_call_train)
        {
            if (crossing.state == CrossingState::Free)
                crossing.call_requested = true;   // вызов принимается только на свободном переезде
            g_call_train = false;
        }
        update_crossing(crossing, anim_dt, anim_time, car_in_zone(car));

        // Состояние переезда в заголовке окна (обновляется только при смене)
        if (crossing.state != shown_state || g_paused != shown_paused)
        {
            shown_state = crossing.state;
            shown_paused = g_paused;
            char title[160];
            snprintf(title, sizeof(title),
                     "Railway crossing | %s%s | W/S/A/D - car, arrows - camera, T - train, Space - pause",
                     crossing_state_name(crossing.state), g_paused ? " (paused)" : "");
            glfwSetWindowTitle(window, title);
        }

        // Матрица вида: камера на круге вокруг цели
        glm::vec3 cam_pos(cam_radius * cos(cam_angle), cam_height, cam_radius * sin(cam_angle));
        glm::mat4 view = glm::lookAt(cam_pos, cam_target, glm::vec3(0.0f, 1.0f, 0.0f));

        // Матрица проекции: перспектива с учётом пропорций окна
        int fb_width, fb_height;
        glfwGetFramebufferSize(window, &fb_width, &fb_height);
        float aspect = (fb_height > 0) ? float(fb_width) / float(fb_height) : 1.0f;
        glm::mat4 proj = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 200.0f);

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(program);
        glUniformMatrix4fv(view_loc, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(proj_loc, 1, GL_FALSE, glm::value_ptr(proj));
        glUniform3fv(view_pos_loc, 1, glm::value_ptr(cam_pos));

        // ---------- Положения объектов (корневые матрицы) ----------

        // Фонари в шахматном порядке: перед переездом и после, кронштейны к дороге
        glm::mat4 lamp1 = glm::translate(glm::mat4(1.0f), glm::vec3(-12.0f, GROUND_Y, 4.6f))
            * glm::rotate(glm::mat4(1.0f), glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4 lamp2 = glm::translate(glm::mat4(1.0f), glm::vec3(12.0f, GROUND_Y, -4.6f))
            * glm::rotate(glm::mat4(1.0f), glm::radians(-90.0f), glm::vec3(0.0f, 1.0f, 0.0f));

        // Шлагбаумы: перед переездом для каждой полосы, стрела перекрывает свою полосу
        glm::mat4 barrier1 = glm::translate(glm::mat4(1.0f), glm::vec3(-4.5f, GROUND_Y, 4.3f))
            * glm::rotate(glm::mat4(1.0f), glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4 barrier2 = glm::translate(glm::mat4(1.0f), glm::vec3(4.5f, GROUND_Y, -4.3f));

        // Светофоры переезда лицом к подъезжающим машинам
        glm::mat4 signal1 = glm::translate(glm::mat4(1.0f), glm::vec3(-6.5f, GROUND_Y, 4.6f))
            * glm::rotate(glm::mat4(1.0f), glm::radians(-90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4 signal2 = glm::translate(glm::mat4(1.0f), glm::vec3(6.5f, GROUND_Y, -4.6f))
            * glm::rotate(glm::mat4(1.0f), glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));

        // Будка дежурного, окном к переезду (повёрнута на 45 градусов)
        glm::mat4 booth = glm::translate(glm::mat4(1.0f), glm::vec3(8.5f, GROUND_Y, -9.0f))
            * glm::rotate(glm::mat4(1.0f), glm::radians(-45.0f), glm::vec3(0.0f, 1.0f, 0.0f));

        // Машина: положение и курс из состояния, обновлённого по клавишам
        glm::mat4 car_root = glm::translate(glm::mat4(1.0f), glm::vec3(car.x, ROAD_Y, car.z))
            * glm::rotate(glm::mat4(1.0f), car.heading, glm::vec3(0.0f, 1.0f, 0.0f));

        // Поезд: голова на рельсах в точке train_z, состав тянется назад (к -Z)
        glm::mat4 train_root = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, ROAD_Y, crossing.train_z));

        // ---------- Точечные источники света ----------
        // Положения берутся из иерархии: мировая точка = корневая матрица объекта * локальная точка
        const glm::vec3 LAMP_LIGHT(2.0f, 1.7f, 1.2f);     // тёплый белый, ярче 1 для дальности
        const glm::vec3 WINDOW_LIGHT(1.5f, 1.1f, 0.6f);   // тёплый жёлтый
        const glm::vec3 SIGNAL_LIGHT(1.5f, 0.15f, 0.08f); // красный
        std::vector<PointLight> point_lights;
        point_lights.push_back(make_point_light(glm::vec3(lamp1 * glm::vec4(1.5f, 5.55f, 0.0f, 1.0f)), LAMP_LIGHT, 0.09f, 0.032f));
        point_lights.push_back(make_point_light(glm::vec3(lamp2 * glm::vec4(1.5f, 5.55f, 0.0f, 1.0f)), LAMP_LIGHT, 0.09f, 0.032f));
        point_lights.push_back(make_point_light(glm::vec3(booth * glm::vec4(0.0f, 1.6f, 1.0f, 1.0f)), WINDOW_LIGHT, 0.35f, 0.44f));
        // Красный отсвет светофоров — только у горящей линзы и только когда сигналы мигают
        if (crossing.lit >= 0)
        {
            float lens_x = (crossing.lit == 0) ? -0.45f : 0.45f;
            point_lights.push_back(make_point_light(glm::vec3(signal1 * glm::vec4(lens_x, 3.32f, 0.4f, 1.0f)), SIGNAL_LIGHT, 0.35f, 0.44f));
            point_lights.push_back(make_point_light(glm::vec3(signal2 * glm::vec4(lens_x, 3.32f, 0.4f, 1.0f)), SIGNAL_LIGHT, 0.35f, 0.44f));
        }
        upload_point_lights(point_lights, point_light_locs, num_point_lights_loc);

        // ---------- Прожекторы ----------
        // Положение — точка (w = 1): матрица её поворачивает и переносит.
        // Направление — вектор (w = 0): матрица его только поворачивает, перенос не действует.
        const glm::vec3 HEADLIGHT(2.0f, 1.9f, 1.6f);       // фары машины
        const glm::vec3 TRAIN_LIGHT(3.0f, 2.9f, 2.6f);     // прожектор тепловоза, ярче и дальше

        std::vector<SpotLight> spot_lights;
        for (int side = -1; side <= 1; side += 2)
        {
            glm::vec3 pos = glm::vec3(car_root * glm::vec4(2.2f, 0.75f, side * 0.62f, 1.0f));
            glm::vec3 dir = glm::vec3(car_root * glm::vec4(1.0f, -0.08f, 0.0f, 0.0f));
            spot_lights.push_back(make_spot_light(pos, dir, HEADLIGHT, 12.0f, 20.0f, 0.09f, 0.032f));
        }
        // Прожектор тепловоза (только пока поезд на сцене): над лобовым стеклом, в системе поезда
        if (crossing.train_active)
        {
            glm::vec3 train_light_pos = glm::vec3(train_root * glm::vec4(0.0f, 3.95f, 0.1f, 1.0f));
            glm::vec3 train_light_dir = glm::vec3(train_root * glm::vec4(0.0f, -0.1f, 1.0f, 0.0f));
            spot_lights.push_back(make_spot_light(train_light_pos, train_light_dir, TRAIN_LIGHT, 8.0f, 14.0f, 0.045f, 0.0075f));
        }
        upload_spot_lights(spot_lights, spot_light_locs, num_spot_lights_loc);

        // ---------- Отрисовка, проход 1: непрозрачные объекты ----------
        const glm::vec3 CAR_COLOUR(0.15f, 0.35f, 0.70f);
        g_transparent_pass = false;
        draw_static_scene(meshes.cube, textures, u);
        draw_street_lamp(lamp1, meshes, u);
        draw_street_lamp(lamp2, meshes, u);
        draw_barrier(barrier1, crossing.barrier_deg, meshes, u);
        draw_barrier(barrier2, crossing.barrier_deg, meshes, u);
        draw_signal(signal1, crossing.lit, meshes, u);
        draw_signal(signal2, crossing.lit, meshes, u);
        draw_booth(booth, meshes, textures, u);
        draw_car(car_root, car.steer_deg, car.spin_deg, CAR_COLOUR, meshes, u);
        if (crossing.train_active)
            draw_train(train_root, crossing.train_spin_deg, meshes, u);

        // ---------- Отрисовка, проход 2: прозрачные стёкла ----------
        // Стёкла есть только у машины и тепловоза. Смешивание включено, запись в буфер глубины
        // выключена (проверка глубины остаётся), объекты рисуются от дальнего к ближнему.
        g_transparent_pass = true;
        glEnable(GL_BLEND);
        glDepthMask(GL_FALSE);
        glEnable(GL_CULL_FACE);

        float car_dist = glm::length(cam_pos - glm::vec3(car.x, ROAD_Y, car.z));
        float train_dist = glm::length(cam_pos - glm::vec3(0.0f, ROAD_Y + 3.5f, crossing.train_z - 1.5f));   // кабина
        bool train_first = crossing.train_active && train_dist > car_dist;   // поезд дальше — его стёкла раньше

        if (train_first)
            draw_train(train_root, crossing.train_spin_deg, meshes, u);
        draw_car(car_root, car.steer_deg, car.spin_deg, CAR_COLOUR, meshes, u);
        if (crossing.train_active && !train_first)
            draw_train(train_root, crossing.train_spin_deg, meshes, u);

        glDisable(GL_CULL_FACE);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        g_transparent_pass = false;

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}

#pragma once
// Источники света: точечные (лампы) и прожекторы (фары), их передача в шейдер массивами.
// Направленный свет неба задаётся один раз в main.

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <vector>

// Размеры массивов источников; совпадают с MAX_POINT_LIGHTS и MAX_SPOT_LIGHTS в шейдере
const int MAX_POINT_LIGHTS = 8;
const int MAX_SPOT_LIGHTS = 4;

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

// Адреса полей одного элемента массива point_lights в шейдере
struct PointLightLocations
{
    GLint position, ambient, diffuse, specular, constant, linear, quadratic;
};

// Адреса полей одного элемента массива spot_lights в шейдере
struct SpotLightLocations
{
    GLint position, direction, ambient, diffuse, specular, constant, linear, quadratic, cut_off, outer_cut_off;
};

// Адреса всех uniform-переменных источников света; запрашиваются один раз при запуске
struct LightLocations
{
    PointLightLocations point[MAX_POINT_LIGHTS];
    GLint point_count;
    SpotLightLocations spot[MAX_SPOT_LIGHTS];
    GLint spot_count;
};

// Точечный источник заданного цвета. linear и quadratic задают дальность действия
// (например, 0.09 и 0.032 — около 50 м, 0.35 и 0.44 — около 13 м).
PointLight make_point_light(const glm::vec3& position, const glm::vec3& colour, float linear, float quadratic);

// Прожектор заданного цвета. Углы конуса задаются в градусах, в шейдер уходят их косинусы.
SpotLight make_spot_light(const glm::vec3& position, const glm::vec3& direction, const glm::vec3& colour,
                          float inner_deg, float outer_deg, float linear, float quadratic);

// Получение адресов полей обоих массивов источников
LightLocations get_light_locations(GLuint program);

// Передача источников в шейдер: число источников и параметры каждого
void upload_point_lights(const std::vector<PointLight>& lights, const LightLocations& loc);
void upload_spot_lights(const std::vector<SpotLight>& lights, const LightLocations& loc);

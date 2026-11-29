#version 400

// Максимальное число точечных источников и прожекторов (размеры массивов в шейдере)
#define MAX_POINT_LIGHTS 8
#define MAX_SPOT_LIGHTS 4

// Направленный источник света (как солнце или луна: лучи параллельны)
struct DirLight
{
    vec3 direction;   // куда летят лучи
    vec3 ambient;     // фоновая составляющая
    vec3 diffuse;     // диффузная составляющая
    vec3 specular;    // зеркальная составляющая
};

// Точечный источник света (лампа): светит во все стороны, яркость затухает с расстоянием
struct PointLight
{
    vec3 position;    // положение в мире
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float constant;   // коэффициенты затухания 1 / (Kc + Kl * d + Kq * d^2)
    float linear;
    float quadratic;
};

// Прожектор (фара): точечный источник, светящий конусом вдоль direction
struct SpotLight
{
    vec3 position;        // положение в мире
    vec3 direction;       // ось конуса (единичный вектор)
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float constant;       // коэффициенты затухания, как у точечного источника
    float linear;
    float quadratic;
    float cut_off;        // косинус внутреннего угла конуса (полная яркость)
    float outer_cut_off;  // косинус внешнего угла конуса (свет гаснет)
};

// Материал объекта
struct Material
{
    vec3 colour;      // фоновый и диффузный коэффициенты (Ka = Kd)
    float specular;   // сила блика Ks
    float shininess;  // степень блеска
    vec3 emission;    // собственное свечение
    bool has_texture; // есть ли у объекта текстура
    vec2 tex_scale;   // размер одного повтора текстуры в метрах (по u и по v)
    float alpha;      // непрозрачность: 1 — непрозрачный, меньше 1 — прозрачный (стекло)
};

in vec3 v_world_pos;
in vec3 v_normal;

uniform DirLight dir_light;
uniform PointLight point_lights[MAX_POINT_LIGHTS];
uniform int num_point_lights;   // сколько элементов массива используется
uniform SpotLight spot_lights[MAX_SPOT_LIGHTS];
uniform int num_spot_lights;
uniform Material material;
uniform sampler2D diffuse_map;  // текстура объекта (текстурный блок 0)
uniform vec3 view_pos;          // положение камеры в мире

out vec4 frag_colour;

// Цвет поверхности в данной точке (Ka = Kd): из текстуры или из материала.
// Вычисляется один раз в main и используется во всех расчётах освещения.
vec3 surface_colour;

// Цвет из текстуры с автоматической генерацией текстурных координат из мировых координат.
// Проекция по граням куба: по главной оси нормали выбирается плоскость, на которую
// проецируется точка; деление на tex_scale задаёт размер повтора в метрах.
vec3 texture_colour(vec3 N)
{
    vec3 n = abs(N);
    vec2 uv;
    if (n.y >= n.x && n.y >= n.z)
        uv = v_world_pos.xz;      // горизонтальная поверхность
    else if (n.x >= n.z)
        uv = v_world_pos.zy;      // стена, обращённая по оси X
    else
        uv = v_world_pos.xy;      // стена, обращённая по оси Z
    return texture(diffuse_map, uv / material.tex_scale).rgb;
}

// Модель Фонга для одного источника.
// La, Ld, Ls — фоновая, диффузная и зеркальная составляющие источника,
// L — направление на источник, N — нормаль, V — направление на камеру (все единичные).
vec3 phong(vec3 La, vec3 Ld, vec3 Ls, vec3 L, vec3 N, vec3 V)
{
    float diff = max(dot(N, L), 0.0);
    vec3 ambient = La * surface_colour;
    vec3 diffuse = Ld * surface_colour * diff;

    // Блик только на стороне, обращённой к источнику
    vec3 specular = vec3(0.0);
    if (diff > 0.0)
    {
        vec3 R = reflect(-L, N);
        specular = Ls * material.specular * pow(max(dot(R, V), 0.0), material.shininess);
    }
    return ambient + diffuse + specular;
}

// Вклад направленного источника
vec3 calc_dir_light(DirLight light, vec3 N, vec3 V)
{
    vec3 L = normalize(-light.direction);
    return phong(light.ambient, light.diffuse, light.specular, L, N, V);
}

// Вклад точечного источника с затуханием по расстоянию
vec3 calc_point_light(PointLight light, vec3 N, vec3 V, vec3 P)
{
    vec3 to_light = light.position - P;
    float d = length(to_light);
    vec3 L = to_light / d;
    float attenuation = 1.0 / (light.constant + light.linear * d + light.quadratic * d * d);
    return phong(light.ambient, light.diffuse, light.specular, L, N, V) * attenuation;
}

// Вклад прожектора: как у точечного источника, но только внутри конуса.
// theta — косинус угла между осью прожектора и направлением на точку;
// между внутренним и внешним углом яркость плавно спадает от 1 до 0.
vec3 calc_spot_light(SpotLight light, vec3 N, vec3 V, vec3 P)
{
    vec3 to_light = light.position - P;
    float d = length(to_light);
    vec3 L = to_light / d;
    float attenuation = 1.0 / (light.constant + light.linear * d + light.quadratic * d * d);

    float theta = dot(-L, normalize(light.direction));
    float intensity = clamp((theta - light.outer_cut_off) / (light.cut_off - light.outer_cut_off), 0.0, 1.0);

    return phong(light.ambient, light.diffuse, light.specular, L, N, V) * attenuation * intensity;
}

void main()
{
    vec3 N = normalize(v_normal);                 // нормаль
    vec3 V = normalize(view_pos - v_world_pos);   // направление на камеру

    // Цвет поверхности: текстура, подкрашенная цветом материала, или просто цвет материала
    surface_colour = material.has_texture ? texture_colour(N) * material.colour : material.colour;

    // Сумма вкладов всех источников и собственное свечение
    vec3 result = material.emission + calc_dir_light(dir_light, N, V);
    for (int i = 0; i < num_point_lights; i++)
        result += calc_point_light(point_lights[i], N, V, v_world_pos);
    for (int i = 0; i < num_spot_lights; i++)
        result += calc_spot_light(spot_lights[i], N, V, v_world_pos);

    // Альфа идёт в смешивание: итог = цвет * alpha + цвет_за_объектом * (1 - alpha)
    frag_colour = vec4(result, material.alpha);
}

#version 400

// Направленный источник света (как солнце или луна: лучи параллельны)
struct DirLight
{
    vec3 direction;   // куда летят лучи
    vec3 ambient;     // фоновая составляющая
    vec3 diffuse;     // диффузная составляющая
    vec3 specular;    // зеркальная составляющая
};

in vec3 v_world_pos;
in vec3 v_normal;

uniform DirLight dir_light;
uniform vec3 view_pos;   // положение камеры в мире
uniform vec3 colour;     // цвет объекта (Ka = Kd)

// Общие параметры блика для всех объектов
const vec3 SPECULAR_K = vec3(0.2);
const float SHININESS = 16.0;

out vec4 frag_colour;

void main()
{
    vec3 N = normalize(v_normal);                    // нормаль
    vec3 L = normalize(-dir_light.direction);        // направление на источник
    vec3 V = normalize(view_pos - v_world_pos);      // направление на камеру
    vec3 R = reflect(-L, N);                         // отражённый луч

    // Три составляющие модели Фонга
    vec3 ambient  = dir_light.ambient * colour;
    vec3 diffuse  = dir_light.diffuse * colour * max(dot(N, L), 0.0);
    vec3 specular = dir_light.specular * SPECULAR_K * pow(max(dot(R, V), 0.0), SHININESS);

    frag_colour = vec4(ambient + diffuse + specular, 1.0);
}
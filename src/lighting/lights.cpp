#include "lighting/lights.h"

#include <cmath>
#include <string>
#include <glm/gtc/type_ptr.hpp>

PointLight make_point_light(const glm::vec3& position, const glm::vec3& colour, float linear, float quadratic)
{
    return { position, colour * 0.05f, colour, colour, 1.0f, linear, quadratic };
}

SpotLight make_spot_light(const glm::vec3& position, const glm::vec3& direction, const glm::vec3& colour,
                          float inner_deg, float outer_deg, float linear, float quadratic)
{
    return { position, glm::normalize(direction), glm::vec3(0.0f), colour, colour, 1.0f, linear, quadratic,
             cos(glm::radians(inner_deg)), cos(glm::radians(outer_deg)) };
}

// Адрес поля элемента массива: например, "point_lights[2].position"
static GLint field_location(GLuint program, const char* array, int index, const char* field)
{
    std::string name = std::string(array) + "[" + std::to_string(index) + "]." + field;
    return glGetUniformLocation(program, name.c_str());
}

LightLocations get_light_locations(GLuint program)
{
    LightLocations loc;
    for (int i = 0; i < MAX_POINT_LIGHTS; i++)
    {
        PointLightLocations& p = loc.point[i];
        p.position  = field_location(program, "point_lights", i, "position");
        p.ambient   = field_location(program, "point_lights", i, "ambient");
        p.diffuse   = field_location(program, "point_lights", i, "diffuse");
        p.specular  = field_location(program, "point_lights", i, "specular");
        p.constant  = field_location(program, "point_lights", i, "constant");
        p.linear    = field_location(program, "point_lights", i, "linear");
        p.quadratic = field_location(program, "point_lights", i, "quadratic");
    }
    loc.point_count = glGetUniformLocation(program, "num_point_lights");

    for (int i = 0; i < MAX_SPOT_LIGHTS; i++)
    {
        SpotLightLocations& s = loc.spot[i];
        s.position      = field_location(program, "spot_lights", i, "position");
        s.direction     = field_location(program, "spot_lights", i, "direction");
        s.ambient       = field_location(program, "spot_lights", i, "ambient");
        s.diffuse       = field_location(program, "spot_lights", i, "diffuse");
        s.specular      = field_location(program, "spot_lights", i, "specular");
        s.constant      = field_location(program, "spot_lights", i, "constant");
        s.linear        = field_location(program, "spot_lights", i, "linear");
        s.quadratic     = field_location(program, "spot_lights", i, "quadratic");
        s.cut_off       = field_location(program, "spot_lights", i, "cut_off");
        s.outer_cut_off = field_location(program, "spot_lights", i, "outer_cut_off");
    }
    loc.spot_count = glGetUniformLocation(program, "num_spot_lights");
    return loc;
}

void upload_point_lights(const std::vector<PointLight>& lights, const LightLocations& loc)
{
    int n = (int)lights.size();
    if (n > MAX_POINT_LIGHTS)
        n = MAX_POINT_LIGHTS;
    glUniform1i(loc.point_count, n);
    for (int i = 0; i < n; i++)
    {
        const PointLightLocations& p = loc.point[i];
        glUniform3fv(p.position, 1, glm::value_ptr(lights[i].position));
        glUniform3fv(p.ambient, 1, glm::value_ptr(lights[i].ambient));
        glUniform3fv(p.diffuse, 1, glm::value_ptr(lights[i].diffuse));
        glUniform3fv(p.specular, 1, glm::value_ptr(lights[i].specular));
        glUniform1f(p.constant, lights[i].constant);
        glUniform1f(p.linear, lights[i].linear);
        glUniform1f(p.quadratic, lights[i].quadratic);
    }
}

void upload_spot_lights(const std::vector<SpotLight>& lights, const LightLocations& loc)
{
    int n = (int)lights.size();
    if (n > MAX_SPOT_LIGHTS)
        n = MAX_SPOT_LIGHTS;
    glUniform1i(loc.spot_count, n);
    for (int i = 0; i < n; i++)
    {
        const SpotLightLocations& s = loc.spot[i];
        glUniform3fv(s.position, 1, glm::value_ptr(lights[i].position));
        glUniform3fv(s.direction, 1, glm::value_ptr(lights[i].direction));
        glUniform3fv(s.ambient, 1, glm::value_ptr(lights[i].ambient));
        glUniform3fv(s.diffuse, 1, glm::value_ptr(lights[i].diffuse));
        glUniform3fv(s.specular, 1, glm::value_ptr(lights[i].specular));
        glUniform1f(s.constant, lights[i].constant);
        glUniform1f(s.linear, lights[i].linear);
        glUniform1f(s.quadratic, lights[i].quadratic);
        glUniform1f(s.cut_off, lights[i].cut_off);
        glUniform1f(s.outer_cut_off, lights[i].outer_cut_off);
    }
}

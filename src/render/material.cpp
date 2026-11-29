#include "render/material.h"

Material matte(const glm::vec3& colour)
{
    return { colour, 0.05f, 8.0f, glm::vec3(0.0f) };
}

Material glossy(const glm::vec3& colour, float specular, float shininess)
{
    return { colour, specular, shininess, glm::vec3(0.0f) };
}

Material glowing(const glm::vec3& colour, const glm::vec3& emission)
{
    return { colour, 0.0f, 8.0f, emission };
}

Material glass(const glm::vec3& colour, float alpha)
{
    Material mat = glossy(colour, 0.9f, 128.0f);
    mat.alpha = alpha;
    return mat;
}

Material textured(GLuint texture, const glm::vec2& scale, const glm::vec3& fallback)
{
    if (texture == 0)
        return matte(fallback);
    Material mat = matte(glm::vec3(1.0f));
    mat.texture = texture;
    mat.tex_scale = scale;
    return mat;
}

Material textured(GLuint texture, float scale, const glm::vec3& fallback)
{
    return textured(texture, glm::vec2(scale), fallback);
}

#include "render/renderer.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

bool g_transparent_pass = false;

Uniforms get_uniform_locations(GLuint program)
{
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
    return u;
}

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

void draw_mesh(const Mesh& mesh, const glm::mat4& model, const glm::vec3& colour, const Uniforms& u)
{
    draw_mesh(mesh, model, matte(colour), u);
}

glm::mat4 box_model(const glm::vec3& center, const glm::vec3& size)
{
    return glm::translate(glm::mat4(1.0f), center) * glm::scale(glm::mat4(1.0f), size);
}

glm::mat4 rotated_model(const glm::vec3& center, const glm::vec3& axis, float angle_deg, const glm::vec3& size)
{
    return glm::translate(glm::mat4(1.0f), center)
         * glm::rotate(glm::mat4(1.0f), glm::radians(angle_deg), axis)
         * glm::scale(glm::mat4(1.0f), size);
}

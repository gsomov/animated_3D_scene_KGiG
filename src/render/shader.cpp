#include "render/shader.h"

#include <stdio.h>
#include <fstream>
#include <sstream>
#include <string>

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

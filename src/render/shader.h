#pragma once
// Шейдерные программы: загрузка шейдеров из файлов, компиляция и связывание.

#include <GL/glew.h>

// Загрузка шейдера из файла и его компиляция.
// Возвращает номер шейдера или 0 при ошибке.
GLuint load_shader(const char* path, GLenum type);

// Сборка шейдерной программы из вершинного и фрагментного шейдеров.
// Возвращает номер программы или 0 при ошибке.
GLuint create_program(const char* vert_path, const char* frag_path);

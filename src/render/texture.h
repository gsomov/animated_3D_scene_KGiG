#pragma once
// Текстуры: загрузка изображений из файлов (библиотека stb_image) в текстурные объекты OpenGL.

#include <GL/glew.h>

// Загрузка текстуры из файла с повторением, мипмапами и анизотропной фильтрацией.
// Возвращает номер текстурного объекта или 0, если файл не найден.
GLuint load_texture(const char* path);

// Текстуры неподвижной части сцены
struct Textures
{
    GLuint grass, asphalt, gravel, wood, deck, bricks;
};

#include "render/texture.h"

#include <stdio.h>

// Реализация библиотеки stb_image подключается ровно в одном .cpp-файле — здесь
#define STB_IMAGE_IMPLEMENTATION
#include "external/stb_image.h"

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

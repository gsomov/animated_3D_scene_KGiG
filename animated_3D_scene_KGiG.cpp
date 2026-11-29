#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <stdio.h>
#include <fstream>
#include <sstream>
#include <string>

// Загрузка шейдера из файла и его компиляция.
// Возвращает номер шейдера или 0 при ошибке.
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

// Сборка шейдерной программы из вершинного и фрагментного шейдеров.
// Возвращает номер программы или 0 при ошибке.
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

// Закрытие окна по клавише Esc
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        glfwSetWindowShouldClose(window, GLFW_TRUE);
}

// Подгонка области вывода под новый размер окна
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

int main()
{
    // Инициализация GLFW
    if (!glfwInit())
    {
        fprintf(stderr, "ERROR: could not start GLFW3\n");
        return 1;
    }

    // Создание окна
    GLFWwindow* window = glfwCreateWindow(1280, 720, "Railway crossing", NULL, NULL);
    if (!window)
    {
        fprintf(stderr, "ERROR: could not open window with GLFW3\n");
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSetKeyCallback(window, key_callback);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    // Загрузка функций OpenGL через GLEW
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK)
    {
        fprintf(stderr, "ERROR: could not start GLEW\n");
        glfwTerminate();
        return 1;
    }

    GLuint program = create_program("shaders/scene.vert", "shaders/scene.frag");
    if (program == 0)
    {
        glfwTerminate();
        return 1;
    }

    // Тестовый треугольник: три вершины в диапазоне от -1 до 1
    float points[] = {
         0.0f,  0.5f, 0.0f,
         0.5f, -0.5f, 0.0f,
        -0.5f, -0.5f, 0.0f
    };

    // Буфер вершин (VBO) — сами координаты в памяти видеокарты
    GLuint vbo = 0;
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(points), points, GL_STATIC_DRAW);

    // Массив вершин (VAO) — описание, как читать буфер: атрибут 0, по 3 float
    GLuint vao = 0;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, NULL);

    printf("Renderer: %s\n", glGetString(GL_RENDERER));
    printf("OpenGL version supported %s\n", glGetString(GL_VERSION));

    glEnable(GL_DEPTH_TEST);
    glClearColor(0.10f, 0.12f, 0.20f, 1.0f);   // вечерний тёмно-синий фон

    // Главный цикл
    while (!glfwWindowShouldClose(window))
    {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(program);
        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
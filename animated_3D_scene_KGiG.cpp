#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <stdio.h>
#include <cmath>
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

    printf("Renderer: %s\n", glGetString(GL_RENDERER));
    printf("OpenGL version supported %s\n", glGetString(GL_VERSION));

    // Вершины: куб 1x1x1 с центром в начале координат (36 вершин),
    // затем земля 20x20 м в плоскости y = 0 (6 вершин)
    float points[] = {
        // передняя грань (z = +0.5)
        -0.5f,-0.5f, 0.5f,   0.5f,-0.5f, 0.5f,   0.5f, 0.5f, 0.5f,
        -0.5f,-0.5f, 0.5f,   0.5f, 0.5f, 0.5f,  -0.5f, 0.5f, 0.5f,
        // задняя грань (z = -0.5)
         0.5f,-0.5f,-0.5f,  -0.5f,-0.5f,-0.5f,  -0.5f, 0.5f,-0.5f,
         0.5f,-0.5f,-0.5f,  -0.5f, 0.5f,-0.5f,   0.5f, 0.5f,-0.5f,
         // левая грань (x = -0.5)
         -0.5f,-0.5f,-0.5f,  -0.5f,-0.5f, 0.5f,  -0.5f, 0.5f, 0.5f,
         -0.5f,-0.5f,-0.5f,  -0.5f, 0.5f, 0.5f,  -0.5f, 0.5f,-0.5f,
         // правая грань (x = +0.5)
          0.5f,-0.5f, 0.5f,   0.5f,-0.5f,-0.5f,   0.5f, 0.5f,-0.5f,
          0.5f,-0.5f, 0.5f,   0.5f, 0.5f,-0.5f,   0.5f, 0.5f, 0.5f,
          // верхняя грань (y = +0.5)
          -0.5f, 0.5f, 0.5f,   0.5f, 0.5f, 0.5f,   0.5f, 0.5f,-0.5f,
          -0.5f, 0.5f, 0.5f,   0.5f, 0.5f,-0.5f,  -0.5f, 0.5f,-0.5f,
          // нижняя грань (y = -0.5)
          -0.5f,-0.5f,-0.5f,   0.5f,-0.5f,-0.5f,   0.5f,-0.5f, 0.5f,
          -0.5f,-0.5f,-0.5f,   0.5f,-0.5f, 0.5f,  -0.5f,-0.5f, 0.5f,
          // земля (y = 0)
          -10.0f, 0.0f, 10.0f,  10.0f, 0.0f, 10.0f,  10.0f, 0.0f,-10.0f,
          -10.0f, 0.0f, 10.0f,  10.0f, 0.0f,-10.0f, -10.0f, 0.0f,-10.0f
    };

    // Буфер вершин (VBO)
    GLuint vbo = 0;
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(points), points, GL_STATIC_DRAW);

    // Массив вершин (VAO): атрибут 0, по 3 float на вершину
    GLuint vao = 0;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, NULL);

    // Адреса uniform-переменных шейдера
    GLint model_loc = glGetUniformLocation(program, "model");
    GLint view_loc = glGetUniformLocation(program, "view");
    GLint proj_loc = glGetUniformLocation(program, "proj");
    GLint colour_loc = glGetUniformLocation(program, "colour");

    // Цвета граней куба: передняя, задняя, левая, правая, верхняя, нижняя
    glm::vec3 face_colours[6] = {
        glm::vec3(0.85f, 0.25f, 0.25f),
        glm::vec3(0.25f, 0.65f, 0.85f),
        glm::vec3(0.30f, 0.80f, 0.35f),
        glm::vec3(0.90f, 0.75f, 0.20f),
        glm::vec3(0.90f, 0.90f, 0.90f),
        glm::vec3(0.40f, 0.40f, 0.40f)
    };

    // Орбитальная камера: угол на круге, радиус круга, высота над землёй
    float cam_angle = 0.8f;                       // радианы
    float cam_radius = 6.0f;                      // метры
    const float cam_height = 3.0f;                // метры
    const glm::vec3 cam_target(0.0f, 0.5f, 0.0f); // точка, куда смотрит камера
    const float CAM_TURN_SPEED = 1.2f;            // радиан в секунду
    const float CAM_ZOOM_SPEED = 5.0f;            // метров в секунду

    glEnable(GL_DEPTH_TEST);
    glClearColor(0.10f, 0.12f, 0.20f, 1.0f);   // вечерний тёмно-синий фон

    double last_time = glfwGetTime();

    // Главный цикл
    while (!glfwWindowShouldClose(window))
    {
        // Время, прошедшее с прошлого кадра
        double now = glfwGetTime();
        float dt = float(now - last_time);
        last_time = now;

        // Управление камерой: клавиша работает, пока зажата
        if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)  cam_angle -= CAM_TURN_SPEED * dt;
        if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) cam_angle += CAM_TURN_SPEED * dt;
        if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)    cam_radius -= CAM_ZOOM_SPEED * dt;
        if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)  cam_radius += CAM_ZOOM_SPEED * dt;
        cam_radius = glm::clamp(cam_radius, 2.0f, 30.0f);

        // Матрица вида: камера на круге вокруг цели
        glm::vec3 cam_pos(cam_radius * cos(cam_angle), cam_height, cam_radius * sin(cam_angle));
        glm::mat4 view = glm::lookAt(cam_pos, cam_target, glm::vec3(0.0f, 1.0f, 0.0f));

        // Матрица проекции: перспектива с учётом пропорций окна
        int fb_width, fb_height;
        glfwGetFramebufferSize(window, &fb_width, &fb_height);
        float aspect = (fb_height > 0) ? float(fb_width) / float(fb_height) : 1.0f;
        glm::mat4 proj = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 200.0f);

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(program);
        glUniformMatrix4fv(view_loc, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(proj_loc, 1, GL_FALSE, glm::value_ptr(proj));
        glBindVertexArray(vao);

        // Земля: матрица модели единичная, объект стоит как задан
        glm::mat4 model(1.0f);
        glUniformMatrix4fv(model_loc, 1, GL_FALSE, glm::value_ptr(model));
        glUniform3f(colour_loc, 0.18f, 0.28f, 0.18f);
        glDrawArrays(GL_TRIANGLES, 36, 6);

        // Куб: поднят на 0.5 м, чтобы стоять на земле, каждая грань своим цветом
        model = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.5f, 0.0f));
        glUniformMatrix4fv(model_loc, 1, GL_FALSE, glm::value_ptr(model));
        for (int i = 0; i < 6; i++)
        {
            glUniform3fv(colour_loc, 1, glm::value_ptr(face_colours[i]));
            glDrawArrays(GL_TRIANGLES, i * 6, 6);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
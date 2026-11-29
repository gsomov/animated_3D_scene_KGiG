// Курсовая работа «Разработка трехмерной сцены "Железнодорожный переезд" с использованием библиотеки OpenGL».
// Главный модуль: окно, загрузка ресурсов и главный цикл
// (ввод -> обновление логики -> источники света -> отрисовка в два прохода).

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <stdio.h>
#include <vector>

#include "render/shader.h"
#include "render/mesh.h"
#include "render/texture.h"
#include "render/renderer.h"
#include "lighting/lights.h"
#include "scene/layout.h"
#include "scene/static_scene.h"
#include "scene/street_lamp.h"
#include "scene/barrier.h"
#include "scene/signal.h"
#include "scene/booth.h"
#include "scene/car_model.h"
#include "scene/train_model.h"
#include "logic/camera.h"
#include "logic/car.h"
#include "logic/collision.h"
#include "logic/crossing.h"

// События клавиш, обрабатываемые в главном цикле
static bool g_call_train = false;   // нажата T — вызвать поезд
static bool g_paused = false;       // пробел — пауза анимации

// Обработка одиночных нажатий: Esc — выход, T — вызов поезда, пробел — пауза
static void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    if (action != GLFW_PRESS)
        return;
    if (key == GLFW_KEY_ESCAPE)
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    if (key == GLFW_KEY_T)
        g_call_train = true;
    if (key == GLFW_KEY_SPACE)
        g_paused = !g_paused;
}

// Подгонка области вывода под новый размер окна
static void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

// Зажата ли клавиша (для управления, которое действует, пока клавиша нажата)
static bool key_down(GLFWwindow* window, int key)
{
    return glfwGetKey(window, key) == GLFW_PRESS;
}

int main()
{
    // ---------- Окно и OpenGL ----------
    if (!glfwInit())
    {
        fprintf(stderr, "ERROR: could not start GLFW3\n");
        return 1;
    }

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

    // ---------- Ресурсы ----------
    // Базовые фигуры сцены
    Meshes meshes;
    meshes.cube = create_cube();
    meshes.cylinder = create_cylinder(32);
    meshes.sphere = create_sphere(16, 32);

    // Текстуры неподвижной части сцены: материалы ambientCG (лицензия CC0), папка textures рядом с проектом
    Textures textures;
    textures.grass = load_texture("textures/Grass005_1K-JPG_Color.jpg");
    textures.asphalt = load_texture("textures/Road012A_1K-JPG_Color.jpg");
    textures.gravel = load_texture("textures/Gravel022_1K-JPG_Color.jpg");
    textures.wood = load_texture("textures/Wood051_1K-JPG_Color.jpg");
    textures.deck = load_texture("textures/Concrete032_1K-JPG_Color.jpg");
    textures.bricks = load_texture("textures/Bricks085_1K-JPG_Color.jpg");

    // Адреса uniform-переменных: запрашиваются один раз, а не в каждом кадре
    GLint view_loc = glGetUniformLocation(program, "view");
    GLint proj_loc = glGetUniformLocation(program, "proj");
    GLint view_pos_loc = glGetUniformLocation(program, "view_pos");
    Uniforms u = get_uniform_locations(program);
    LightLocations light_locs = get_light_locations(program);

    // Постоянные параметры: текстурный блок и направленный свет вечернего неба
    glUseProgram(program);
    glUniform1i(glGetUniformLocation(program, "diffuse_map"), 0);   // текстура берётся из блока 0
    glUniform3f(glGetUniformLocation(program, "dir_light.direction"), -0.5f, -0.8f, -0.3f);
    glUniform3f(glGetUniformLocation(program, "dir_light.ambient"), 0.12f, 0.13f, 0.18f);
    glUniform3f(glGetUniformLocation(program, "dir_light.diffuse"), 0.35f, 0.40f, 0.55f);
    glUniform3f(glGetUniformLocation(program, "dir_light.specular"), 0.40f, 0.45f, 0.60f);

    glEnable(GL_DEPTH_TEST);
    glClearColor(0.10f, 0.12f, 0.20f, 1.0f);   // вечерний тёмно-синий фон
    // Смешивание для прозрачных объектов: итог = цвет * alpha + цвет_за_объектом * (1 - alpha).
    // Само смешивание включается только на время прозрачного прохода.
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // ---------- Состояние сцены ----------
    OrbitCamera camera;
    CarState car;                     // машина стоит на своей полосе перед переездом
    Crossing crossing;                // переезд свободен, поезда нет
    float anim_time = 0.0f;           // время анимации: не идёт во время паузы
    CrossingState shown_state = CrossingState::Opening;   // состояние в заголовке окна
    bool shown_paused = true;

    // Неподвижные объекты: корневые матрицы по местам из scene/layout.h
    const glm::mat4 lamp1 = placement_matrix(LAMP_1);
    const glm::mat4 lamp2 = placement_matrix(LAMP_2);
    const glm::mat4 barrier1 = placement_matrix(BARRIER_1);
    const glm::mat4 barrier2 = placement_matrix(BARRIER_2);
    const glm::mat4 signal1 = placement_matrix(SIGNAL_1);
    const glm::mat4 signal2 = placement_matrix(SIGNAL_2);
    const glm::mat4 booth = placement_matrix(BOOTH);

    const glm::vec3 CAR_COLOUR(0.15f, 0.35f, 0.70f);
    double last_time = glfwGetTime();

    // ---------- Главный цикл ----------
    while (!glfwWindowShouldClose(window))
    {
        // Время, прошедшее с прошлого кадра
        double now = glfwGetTime();
        float dt = float(now - last_time);
        last_time = now;

        // ---------- Ввод и логика ----------
        // Камера: стрелки (клавиша действует, пока зажата)
        CameraInput cam_input = { key_down(window, GLFW_KEY_LEFT), key_down(window, GLFW_KEY_RIGHT),
                                  key_down(window, GLFW_KEY_UP),   key_down(window, GLFW_KEY_DOWN) };
        update_camera(camera, cam_input, dt);

        // Машина: W/S — газ и тормоз (задний ход), A/D — руль.
        // Пока переезд не свободен, зона между шлагбаумами для машины закрыта.
        CarInput car_input = { key_down(window, GLFW_KEY_W), key_down(window, GLFW_KEY_S),
                               key_down(window, GLFW_KEY_A), key_down(window, GLFW_KEY_D) };
        update_car(car, car_input, dt, crossing.state != CrossingState::Free);

        // Переезд и поезд: на паузе время анимации стоит, автомат и поезд замирают
        float anim_dt = g_paused ? 0.0f : dt;
        anim_time += anim_dt;
        if (g_call_train)
        {
            if (crossing.state == CrossingState::Free)
                crossing.call_requested = true;   // вызов принимается только на свободном переезде
            g_call_train = false;
        }
        update_crossing(crossing, anim_dt, anim_time, car_in_zone(car));

        // Состояние переезда в заголовке окна (обновляется только при смене)
        if (crossing.state != shown_state || g_paused != shown_paused)
        {
            shown_state = crossing.state;
            shown_paused = g_paused;
            char title[160];
            snprintf(title, sizeof(title),
                     "Railway crossing | %s%s | W/S/A/D - car, arrows - camera, T - train, Space - pause",
                     crossing_state_name(crossing.state), g_paused ? " (paused)" : "");
            glfwSetWindowTitle(window, title);
        }

        // ---------- Камера и проекция ----------
        glm::vec3 cam_pos = camera_position(camera);
        glm::mat4 view = camera_view(camera);
        int fb_width, fb_height;
        glfwGetFramebufferSize(window, &fb_width, &fb_height);
        float aspect = (fb_height > 0) ? float(fb_width) / float(fb_height) : 1.0f;
        glm::mat4 proj = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 200.0f);

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUseProgram(program);
        glUniformMatrix4fv(view_loc, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(proj_loc, 1, GL_FALSE, glm::value_ptr(proj));
        glUniform3fv(view_pos_loc, 1, glm::value_ptr(cam_pos));

        // Подвижные объекты: машина (положение и курс) и поезд (голова в точке train_z, состав к -Z)
        glm::mat4 car_root = glm::translate(glm::mat4(1.0f), glm::vec3(car.x, ROAD_Y, car.z))
                           * glm::rotate(glm::mat4(1.0f), car.heading, glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4 train_root = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, ROAD_Y, crossing.train_z));

        // ---------- Точечные источники света ----------
        // Положения берутся из иерархии: мировая точка = корневая матрица объекта * локальная точка
        const glm::vec3 LAMP_LIGHT(2.0f, 1.7f, 1.2f);     // тёплый белый, ярче 1 для дальности
        const glm::vec3 WINDOW_LIGHT(1.5f, 1.1f, 0.6f);   // тёплый жёлтый
        const glm::vec3 SIGNAL_LIGHT(1.5f, 0.15f, 0.08f); // красный

        std::vector<PointLight> point_lights;
        point_lights.push_back(make_point_light(glm::vec3(lamp1 * glm::vec4(LAMP_LIGHT_LOCAL, 1.0f)), LAMP_LIGHT, 0.09f, 0.032f));
        point_lights.push_back(make_point_light(glm::vec3(lamp2 * glm::vec4(LAMP_LIGHT_LOCAL, 1.0f)), LAMP_LIGHT, 0.09f, 0.032f));
        point_lights.push_back(make_point_light(glm::vec3(booth * glm::vec4(BOOTH_LIGHT_LOCAL, 1.0f)), WINDOW_LIGHT, 0.35f, 0.44f));
        // Красный отсвет светофоров — только у горящей линзы и только когда сигналы мигают
        if (crossing.lit >= 0)
        {
            glm::vec4 lens(crossing.lit == 0 ? -SIGNAL_LENS_X : SIGNAL_LENS_X, SIGNAL_LENS_Y, 0.4f, 1.0f);
            point_lights.push_back(make_point_light(glm::vec3(signal1 * lens), SIGNAL_LIGHT, 0.35f, 0.44f));
            point_lights.push_back(make_point_light(glm::vec3(signal2 * lens), SIGNAL_LIGHT, 0.35f, 0.44f));
        }
        upload_point_lights(point_lights, light_locs);

        // ---------- Прожекторы ----------
        // Положение — точка (w = 1): матрица её поворачивает и переносит.
        // Направление — вектор (w = 0): матрица его только поворачивает, перенос не действует.
        const glm::vec3 HEADLIGHT(2.0f, 1.9f, 1.6f);       // фары машины
        const glm::vec3 TRAIN_LIGHT(3.0f, 2.9f, 2.6f);     // прожектор тепловоза, ярче и дальше

        std::vector<SpotLight> spot_lights;
        for (int side = -1; side <= 1; side += 2)
        {
            glm::vec3 local = CAR_HEADLIGHT_LOCAL + glm::vec3(0.0f, 0.0f, side * CAR_HEADLIGHT_Z);
            glm::vec3 pos = glm::vec3(car_root * glm::vec4(local, 1.0f));
            glm::vec3 dir = glm::vec3(car_root * glm::vec4(CAR_HEADLIGHT_DIR, 0.0f));
            spot_lights.push_back(make_spot_light(pos, dir, HEADLIGHT, 12.0f, 20.0f, 0.09f, 0.032f));
        }
        if (crossing.train_active)   // прожектор тепловоза — только пока поезд на сцене
        {
            glm::vec3 pos = glm::vec3(train_root * glm::vec4(TRAIN_LIGHT_LOCAL, 1.0f));
            glm::vec3 dir = glm::vec3(train_root * glm::vec4(TRAIN_LIGHT_DIR, 0.0f));
            spot_lights.push_back(make_spot_light(pos, dir, TRAIN_LIGHT, 8.0f, 14.0f, 0.045f, 0.0075f));
        }
        upload_spot_lights(spot_lights, light_locs);

        // ---------- Отрисовка, проход 1: непрозрачные объекты ----------
        g_transparent_pass = false;
        draw_static_scene(meshes.cube, textures, u);
        draw_street_lamp(lamp1, meshes, u);
        draw_street_lamp(lamp2, meshes, u);
        draw_barrier(barrier1, crossing.barrier_deg, meshes, u);
        draw_barrier(barrier2, crossing.barrier_deg, meshes, u);
        draw_signal(signal1, crossing.lit, meshes, u);
        draw_signal(signal2, crossing.lit, meshes, u);
        draw_booth(booth, meshes, textures, u);
        draw_car(car_root, car.steer_deg, car.spin_deg, CAR_COLOUR, meshes, u);
        if (crossing.train_active)
            draw_train(train_root, crossing.train_spin_deg, meshes, u);

        // ---------- Отрисовка, проход 2: прозрачные стёкла ----------
        // Стёкла есть только у машины и тепловоза. Смешивание включено, запись в буфер глубины
        // выключена (проверка глубины остаётся), объекты рисуются от дальнего к ближнему.
        g_transparent_pass = true;
        glEnable(GL_BLEND);
        glDepthMask(GL_FALSE);
        glEnable(GL_CULL_FACE);

        float car_dist = glm::length(cam_pos - glm::vec3(car_root[3]));
        float train_dist = glm::length(cam_pos - glm::vec3(train_root * glm::vec4(TRAIN_CAB_LOCAL, 1.0f)));
        bool train_first = crossing.train_active && train_dist > car_dist;   // поезд дальше — его стёкла раньше

        if (train_first)
            draw_train(train_root, crossing.train_spin_deg, meshes, u);
        draw_car(car_root, car.steer_deg, car.spin_deg, CAR_COLOUR, meshes, u);
        if (crossing.train_active && !train_first)
            draw_train(train_root, crossing.train_spin_deg, meshes, u);

        glDisable(GL_CULL_FACE);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        g_transparent_pass = false;

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}

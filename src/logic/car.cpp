#include "logic/car.h"
#include "logic/collision.h"

#include <cmath>
#include <glm/glm.hpp>

// Параметры движения машины
static const float CAR_ACCEL = 4.0f;          // разгон, м/с^2
static const float CAR_BRAKE = 6.0f;          // торможение, м/с^2
static const float CAR_FRICTION = 2.0f;       // замедление накатом, м/с^2
static const float CAR_MAX_SPEED = 15.0f;     // максимальная скорость вперёд, м/с (54 км/ч)
static const float CAR_MAX_REVERSE = 4.0f;    // максимальная скорость назад, м/с
static const float STEER_SPEED = 60.0f;       // скорость поворота руля, градусов в секунду
static const float STEER_RETURN = 90.0f;      // скорость возврата руля в ноль, градусов в секунду
static const float STEER_MAX = 30.0f;         // наибольший угол поворота колёс, градусы
static const float WHEELBASE = 2.7f;          // колёсная база (расстояние между осями), м
static const float WHEEL_RADIUS = 0.32f;      // радиус колеса, м
static const float CAR_LIMIT = 115.0f;        // машина не выезжает за край травы (240 x 240 м), м

// Движение по велосипедной модели: курс меняется на (v / L) * tan(delta) * dt.
void update_car(CarState& car, const CarInput& input, float dt, bool zone_closed)
{
    // Скорость: газ (при заднем ходе — тормоз), тормоз, после остановки — задний ход
    if (input.gas)
        car.speed += ((car.speed < 0.0f) ? CAR_BRAKE : CAR_ACCEL) * dt;
    else if (input.brake)
        car.speed -= ((car.speed > 0.0f) ? CAR_BRAKE : CAR_ACCEL) * dt;
    else if (car.speed > 0.0f)
        car.speed = glm::max(0.0f, car.speed - CAR_FRICTION * dt);   // накат до остановки
    else
        car.speed = glm::min(0.0f, car.speed + CAR_FRICTION * dt);
    car.speed = glm::clamp(car.speed, -CAR_MAX_REVERSE, CAR_MAX_SPEED);

    // Руль: влево/вправо поворачивают, без нажатия руль возвращается в ноль
    if (input.left)
        car.steer_deg += STEER_SPEED * dt;
    else if (input.right)
        car.steer_deg -= STEER_SPEED * dt;
    else if (car.steer_deg > 0.0f)
        car.steer_deg = glm::max(0.0f, car.steer_deg - STEER_RETURN * dt);
    else
        car.steer_deg = glm::min(0.0f, car.steer_deg + STEER_RETURN * dt);
    car.steer_deg = glm::clamp(car.steer_deg, -STEER_MAX, STEER_MAX);

    // Велосипедная модель: поворот курса и движение в направлении, куда смотрит машина.
    // rotate(heading, Y) переводит «вперёд» (+X) в (cos, 0, -sin), отсюда минус у z.
    CarState before = car;
    car.heading += car.speed / WHEELBASE * tan(glm::radians(car.steer_deg)) * dt;
    car.x += car.speed * cos(car.heading) * dt;
    car.z -= car.speed * sin(car.heading) * dt;

    // Столкновение: машина остаётся на прежнем месте и останавливается
    if (car_collides(car, zone_closed))
    {
        car.x = before.x;
        car.z = before.z;
        car.heading = before.heading;
        car.speed = 0.0f;
    }

    // Машина может съезжать на траву, но не выезжает за край сцены: там останавливается
    if (fabs(car.x) > CAR_LIMIT || fabs(car.z) > CAR_LIMIT)
    {
        car.x = glm::clamp(car.x, -CAR_LIMIT, CAR_LIMIT);
        car.z = glm::clamp(car.z, -CAR_LIMIT, CAR_LIMIT);
        car.speed = 0.0f;
    }

    // Вращение колёс: угол = пройденный путь / радиус колеса
    car.spin_deg += glm::degrees(car.speed * dt / WHEEL_RADIUS);
}

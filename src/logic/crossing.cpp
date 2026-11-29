#include "logic/crossing.h"
#include "logic/collision.h"
#include "scene/layout.h"

#include <glm/glm.hpp>

// Параметры переезда и поезда
static const float FREE_TIME = 20.0f;          // сколько переезд свободен до следующего поезда, с
static const float BARRIER_TIME = 3.0f;        // время опускания и подъёма стрелы, с
static const float TRAIN_SPEED = 15.0f;        // скорость поезда, м/с (54 км/ч)
static const float TRAIN_START_Z = -60.0f;     // где появляется голова поезда
static const float TRAIN_END_Z = 119.0f;       // где поезд исчезает (голова у конца рельсов)
static const float TRAIN_WHEEL_RADIUS = 0.5f;  // радиус колеса поезда, м
static const float BLINK_RATE = 2.0f;          // смен фонарей светофора в секунду

const char* crossing_state_name(CrossingState s)
{
    switch (s)
    {
    case CrossingState::Free:    return "Free";
    case CrossingState::Closing: return "Closing";
    case CrossingState::Train:   return "Train";
    default:                     return "Opening";
    }
}

void update_crossing(Crossing& cr, float dt, float anim_time, bool car_in_zone)
{
    cr.state_time += dt;

    switch (cr.state)
    {
    case CrossingState::Free:
        // Стрелы подняты, сигналы погашены. Закрываться можно, только если в зоне нет машины.
        cr.barrier_deg = BARRIER_OPEN_DEG;
        if ((cr.state_time >= FREE_TIME || cr.call_requested) && !car_in_zone)
        {
            cr.state = CrossingState::Closing;
            cr.state_time = 0.0f;
            cr.call_requested = false;
        }
        break;

    case CrossingState::Closing:
    {
        // Стрелы плавно опускаются: линейная интерполяция угла по прогрессу 0..1
        float progress = glm::min(cr.state_time / BARRIER_TIME, 1.0f);
        cr.barrier_deg = BARRIER_OPEN_DEG + (0.0f - BARRIER_OPEN_DEG) * progress;
        if (cr.state_time >= BARRIER_TIME)
        {
            // Стрелы опущены — появляется поезд
            cr.state = CrossingState::Train;
            cr.state_time = 0.0f;
            cr.train_active = true;
            cr.train_z = TRAIN_START_Z;
        }
        break;
    }

    case CrossingState::Train:
        // Переход по условию, а не по времени: хвост поезда уехал за переезд
        cr.barrier_deg = 0.0f;
        if (cr.train_z - TRAIN_LENGTH > ZONE_HALF_Z + 1.0f)
        {
            cr.state = CrossingState::Opening;
            cr.state_time = 0.0f;
        }
        break;

    case CrossingState::Opening:
    {
        // Стрелы плавно поднимаются
        float progress = glm::min(cr.state_time / BARRIER_TIME, 1.0f);
        cr.barrier_deg = 0.0f + (BARRIER_OPEN_DEG - 0.0f) * progress;
        if (cr.state_time >= BARRIER_TIME)
        {
            cr.state = CrossingState::Free;
            cr.state_time = 0.0f;
        }
        break;
    }
    }

    // Сигналы мигают поочерёдно, пока переезд закрывается и пока идёт поезд
    if (cr.state == CrossingState::Closing || cr.state == CrossingState::Train)
        cr.lit = (int)(anim_time * BLINK_RATE) % 2;
    else
        cr.lit = -1;

    // Поезд едет независимо от автомата, пока не дойдёт до конца рельсов
    if (cr.train_active)
    {
        cr.train_z += TRAIN_SPEED * dt;
        cr.train_spin_deg += glm::degrees(TRAIN_SPEED * dt / TRAIN_WHEEL_RADIUS);
        if (cr.train_z > TRAIN_END_Z)
            cr.train_active = false;
    }
}

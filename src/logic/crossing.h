#pragma once
// Автомат переезда (конечный автомат по таймеру): Свободно -> Закрывается -> Поезд -> Открывается.
// Управляет углом стрел шлагбаумов, миганием светофоров и движением поезда.

// Состояния переезда
enum class CrossingState { Free, Closing, Train, Opening };

// Угол поднятой стрелы шлагбаума, градусы
const float BARRIER_OPEN_DEG = 80.0f;

// Состояние переезда и поезда
struct Crossing
{
    CrossingState state = CrossingState::Free;
    float state_time = 0.0f;                  // сколько секунд прошло в текущем состоянии
    float barrier_deg = BARRIER_OPEN_DEG;     // текущий угол подъёма стрел
    int lit = -1;                             // горящий фонарь светофоров: -1 — оба погашены
    bool call_requested = false;              // вызов поезда клавишей T
    bool train_active = false;                // поезд на сцене
    float train_z = 0.0f;                     // положение головы поезда по Z
    float train_spin_deg = 0.0f;              // угол проворота колёс поезда
};

// Название состояния для заголовка окна
const char* crossing_state_name(CrossingState s);

// Обновление автомата за время dt.
// anim_time — время анимации (для мигания), car_in_zone — машина стоит в зоне переезда.
void update_crossing(Crossing& cr, float dt, float anim_time, bool car_in_zone);

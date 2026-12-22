#include "game.h"

#include <cstdio>
#include <cstdlib>

// Joystick calibration: raw readings at the two ends of travel
static const float JOY_MIN = 0.10f;
static const float JOY_MAX = 0.90f;
static const float JOY_DEADZONE = 0.03f;
static const float JOY_SMOOTHING = 0.15f;   // weight of each new reading
static const float SHOOTER_MAX_SPEED = 5.0f; // pixels per frame

// Hand distances mapped to the bottom and top of the screen
static const int TOF_MIN_MM = 20;
static const int TOF_MAX_MM = 300;

template <typename T>
static T clamp(T value, T low, T high) {
    return value < low ? low : (value > high ? high : value);
}

Game::Game() : state(WAIT_START), fire_mode(FIRE_MANUAL), joystick_filtered(0.5f),
               shooter_y_exact(SCREEN_H / 2.0f) {
    reset();
}

void Game::reset() {
    shooter_y = SCREEN_H / 2;
    shooter_y_exact = SCREEN_H / 2.0f;
    avoider_y = SCREEN_H / 2;
    for (int i = 0; i < MAX_BULLETS; i++) {
        bullets[i].active = false;
        bullets[i].x = 0;
        bullets[i].y = 0;
    }
    score_ms = 0;
    auto_fire_ms = 0;
}

void Game::start() {
    reset();
    state = RUNNING;
}

void Game::fire() {
    if (state == RUNNING) {
        spawn_bullet();
    }
}

void Game::toggle_fire_mode() {
    fire_mode = (fire_mode == FIRE_MANUAL) ? FIRE_AUTO : FIRE_MANUAL;
    auto_fire_ms = 0;
}

void Game::set_avoider_distance(uint16_t mm) {
    // Hand close to the sensor: bottom of the screen. Hand far away: top.
    int d = clamp<int>(mm, TOF_MIN_MM, TOF_MAX_MM);
    float t = (float)(d - TOF_MIN_MM) / (TOF_MAX_MM - TOF_MIN_MM);
    avoider_y = (int)((SCREEN_H - 1) * (1.0f - t) + 0.5f);
}

void Game::update(float joystick) {
    if (state != RUNNING) {
        return;
    }

    move_shooter(joystick);

    if (fire_mode == FIRE_AUTO) {
        auto_fire_ms += FRAME_MS;
        if (auto_fire_ms >= AUTO_FIRE_PERIOD_MS) {
            auto_fire_ms = 0;
            spawn_bullet();
        }
    }

    move_bullets();
    score_ms += FRAME_MS;
}

void Game::move_shooter(float joystick) {
    // Low-pass filter to remove ADC noise, then treat the stick as a speed control
    joystick_filtered += (joystick - joystick_filtered) * JOY_SMOOTHING;

    const float center = (JOY_MIN + JOY_MAX) / 2.0f;
    const float half_range = (JOY_MAX - JOY_MIN) / 2.0f;
    float offset = clamp(joystick_filtered, JOY_MIN, JOY_MAX) - center;
    if (offset > -JOY_DEADZONE && offset < JOY_DEADZONE) {
        offset = 0.0f;
    }

    shooter_y_exact -= offset / half_range * SHOOTER_MAX_SPEED;
    shooter_y_exact = clamp(shooter_y_exact, 0.0f, (float)(SCREEN_H - 1));
    shooter_y = (int)(shooter_y_exact + 0.5f);
}

void Game::spawn_bullet() {
    for (int i = 0; i < MAX_BULLETS; i++) {
        if (!bullets[i].active) {
            bullets[i].active = true;
            bullets[i].x = SHOOTER_X + 8;
            bullets[i].y = shooter_y;
            return;
        }
    }
}

void Game::move_bullets() {
    for (int i = 0; i < MAX_BULLETS; i++) {
        Bullet &b = bullets[i];
        if (!b.active) {
            continue;
        }
        b.x += BULLET_SPEED;
        if (b.x > SCREEN_W) {
            b.active = false;
        } else if (abs(b.x - AVOIDER_X) <= HIT_X_TOL && abs(b.y - avoider_y) <= HIT_Y_TOL) {
            b.active = false;
            state = GAME_OVER;
        }
    }
}

int Game::serialize(char *buf, size_t size) const {
    return snprintf(buf, size, "G:%d S:%d A:%d M:%d B:%d,%d,%d;%d,%d,%d;%d,%d,%d T:%lu\n",
                    (int)state, shooter_y, avoider_y, (int)fire_mode,
                    (int)bullets[0].active, bullets[0].x, bullets[0].y,
                    (int)bullets[1].active, bullets[1].x, bullets[1].y,
                    (int)bullets[2].active, bullets[2].x, bullets[2].y,
                    (unsigned long)score_ms);
}

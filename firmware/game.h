#ifndef GAME_H
#define GAME_H

#include <cstddef>
#include <cstdint>

// Game rules only: no hardware access, so this also builds and runs on a PC.

const int SCREEN_W = 160;
const int SCREEN_H = 128;
const int SHOOTER_X = 10;
const int AVOIDER_X = 150;

const int FRAME_MS = 50;              // 20 frames per second
const int BULLET_SPEED = 4;           // pixels per frame
const int MAX_BULLETS = 3;
const int AUTO_FIRE_PERIOD_MS = 700;

const int HIT_X_TOL = 4;              // collision box half-width
const int HIT_Y_TOL = 8;              // collision box half-height

enum GameState { WAIT_START = 0, RUNNING = 1, GAME_OVER = 2 };
enum FireMode { FIRE_MANUAL = 0, FIRE_AUTO = 1 };

struct Bullet {
    bool active;
    int x;
    int y;
};

class Game {
public:
    Game();

    void start();                             // begin a new round
    void fire();                              // ignored unless a round is running
    void toggle_fire_mode();
    void set_avoider_distance(uint16_t mm);   // hand distance from the ToF sensor
    void update(float joystick);              // advance one frame; joystick is 0.0 to 1.0

    // Writes one text line describing the game. Returns its length.
    int serialize(char *buf, size_t size) const;

    GameState state;
    FireMode fire_mode;
    int shooter_y;
    int avoider_y;
    Bullet bullets[MAX_BULLETS];
    uint32_t score_ms;                        // how long the avoider has survived

private:
    void reset();
    void move_shooter(float joystick);
    void spawn_bullet();
    void move_bullets();

    float joystick_filtered;
    float shooter_y_exact;
    int auto_fire_ms;
};

#endif

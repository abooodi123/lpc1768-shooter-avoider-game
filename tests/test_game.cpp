// Runs the game rules on a PC:
//   g++ -std=c++14 -Wall -Wextra -Ifirmware tests/test_game.cpp firmware/game.cpp -o tests/test_game && tests/test_game
#undef NDEBUG
#include "game.h"

#include <cassert>
#include <cstdio>
#include <cstring>

static void run_frames(Game &g, int frames, float joystick = 0.5f) {
    for (int i = 0; i < frames; i++) g.update(joystick);
}

int main() {
    Game g;
    g.fire();
    run_frames(g, 10);
    assert(g.state == WAIT_START && g.score_ms == 0 && !g.bullets[0].active);

    // Hand distance maps to the full screen height and is limited at both ends
    g.set_avoider_distance(0);    assert(g.avoider_y == SCREEN_H - 1);
    g.set_avoider_distance(300);  assert(g.avoider_y == 0);
    g.set_avoider_distance(2000); assert(g.avoider_y == 0);

    // The joystick moves the shooter to either edge and no further
    g.start();
    g.set_avoider_distance(300);
    run_frames(g, 100, 0.0f); assert(g.shooter_y == SCREEN_H - 1);
    run_frames(g, 100, 1.0f); assert(g.shooter_y == 0);

    // A bullet level with the avoider ends the round and freezes the score
    g.start();
    g.fire();
    run_frames(g, 60);
    assert(g.state == GAME_OVER);
    uint32_t score = g.score_ms;
    run_frames(g, 10);
    assert(g.score_ms == score && score == 32 * FRAME_MS);

    // A bullet that misses leaves the screen
    Game miss;
    miss.start();
    miss.set_avoider_distance(300);
    miss.fire();
    run_frames(miss, 60);
    assert(miss.state == RUNNING && !miss.bullets[0].active);

    // Auto-fire shoots every 700 ms, with at most three bullets in flight
    miss.toggle_fire_mode();
    run_frames(miss, 13); assert(!miss.bullets[0].active);
    run_frames(miss, 1);  assert(miss.bullets[0].active);

    char line[96];
    int n = miss.serialize(line, sizeof(line));
    assert(n > 0 && n < (int)sizeof(line) && line[n - 1] == '\n');
    fputs(line, stdout);
    return 0;
}

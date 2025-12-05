#include "rami.h"

void game_render() {
    rami->background_color[0] = 0.1f;
    rami->background_color[1] = 0.5f;
    rami->background_color[2] = 0.2f;
}

void game_input() {
    if (rami->mouse_button_left) {
        LOG_INPUT("Game handling mouse click at: %.0f, %.0f\n", rami->mouse_x, rami->mouse_y);
    }
}
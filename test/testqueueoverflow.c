#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "SDL.h"

int main(int argc, char *argv[]) {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window *window = SDL_CreateWindow("Test", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, 640, 480, SDL_WINDOW_HIDDEN);
    if (!window) {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    Uint32 windowID = SDL_GetWindowID(window);
    Uint64 start_time = SDL_GetPerformanceCounter();

    int i;
    for (i = 0; i < 50; i++) {
        SDL_Event ev;
        SDL_zero(ev);
        ev.type = SDL_KEYDOWN;
        ev.key.windowID = windowID;
        ev.key.keysym.sym = SDLK_a + (i % 26);
        SDL_PushEvent(&ev);
    }

    for (i = 0; i < 10000; i++) {
        SDL_Event ev;
        SDL_zero(ev);
        ev.type = SDL_MOUSEMOTION;
        ev.motion.windowID = windowID;
        ev.motion.which = 1;
        ev.motion.x = i;
        ev.motion.y = i;
        ev.motion.xrel = 1;
        ev.motion.yrel = 1;
        SDL_PushEvent(&ev);
    }

    for (i = 0; i < 50; i++) {
        SDL_Event ev;
        SDL_zero(ev);
        ev.type = SDL_KEYUP;
        ev.key.windowID = windowID;
        ev.key.keysym.sym = SDLK_a + (i % 26);
        SDL_PushEvent(&ev);
    }

    int motion_count = 0;
    int keydown_count = 0;
    int keyup_count = 0;
    int last_motion_x = -1;
    int last_motion_y = -1;

    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_MOUSEMOTION) {
            motion_count++;
            last_motion_x = ev.motion.x;
            last_motion_y = ev.motion.y;
        } else if (ev.type == SDL_KEYDOWN) {
            keydown_count++;
        } else if (ev.type == SDL_KEYUP) {
            keyup_count++;
        }
    }

    Uint64 end_time = SDL_GetPerformanceCounter();
    double duration_ms = (double)((end_time - start_time) * 1000) / SDL_GetPerformanceFrequency();

    printf("Duration: %.2f ms\n", duration_ms);
    printf("Motion events processed: %d\n", motion_count);
    printf("Keydown events processed: %d\n", keydown_count);
    printf("Keyup events processed: %d\n", keyup_count);
    printf("Last motion pos: (%d, %d)\n", last_motion_x, last_motion_y);

    if (keydown_count != 50) {
        fprintf(stderr, "Error: Expected 50 KEYDOWN events, got %d\n", keydown_count);
        return 1;
    }
    if (keyup_count != 50) {
        fprintf(stderr, "Error: Expected 50 KEYUP events, got %d\n", keyup_count);
        return 1;
    }
    if (motion_count >= 10000) {
        fprintf(stderr, "Error: Motion events were not coalesced (got %d)\n", motion_count);
        return 1;
    }
    if (motion_count == 0) {
        fprintf(stderr, "Error: No motion events processed\n");
        return 1;
    }
    if (last_motion_x != 9999 || last_motion_y != 9999) {
        fprintf(stderr, "Error: Final cursor position lost (got %d, %d)\n", last_motion_x, last_motion_y);
        return 1;
    }
    if (duration_ms > 100.0) {
        fprintf(stderr, "Error: Latency too high (%.2f ms)\n", duration_ms);
        return 1;
    }

    printf("All tests passed!\n");
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}

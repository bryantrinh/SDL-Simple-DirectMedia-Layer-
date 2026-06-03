/*
  Simple DirectMedia Layer
  Copyright (C) 1997-2026 Sam Lantinga <slouken@libsdl.org>

  This software is provided 'as-is', without any express or implied
  warranty.  In no event will the authors be held liable for any damages
  arising from the use of this software.
*/

#include "SDL_events_c.h"

int SDL_SendMouseMotion(void *window, unsigned int mouseID, int relative, int x, int y) {
    SDL_Event event;
    event.type = SDL_MOUSEMOTION;
    event.motion.timestamp = 0;
    event.motion.windowID = window ? 1 : 0;
    event.motion.which = mouseID;
    event.motion.state = 0;
    event.motion.x = x;
    event.motion.y = y;
    
    if (relative) {
        event.motion.xrel = x;
        event.motion.yrel = y;
    } else {
        static int last_x = 0;
        static int last_y = 0;
        event.motion.xrel = x - last_x;
        event.motion.yrel = y - last_y;
        last_x = x;
        last_y = y;
    }
    
    return SDL_PushEvent(&event);
}

int SDL_SendMouseButton(void *window, unsigned int mouseID, unsigned char button, unsigned char state, int x, int y) {
    SDL_Event event;
    event.type = (state == 1) ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP;
    event.button.timestamp = 0;
    event.button.windowID = window ? 1 : 0;
    event.button.which = mouseID;
    event.button.button = button;
    event.button.state = state;
    event.button.clicks = 1;
    event.button.x = x;
    event.button.y = y;
    
    return SDL_PushEvent(&event);
}

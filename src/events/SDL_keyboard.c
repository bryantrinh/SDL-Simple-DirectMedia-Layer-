/*
  Simple DirectMedia Layer
  Copyright (C) 1997-2026 Sam Lantinga <slouken@libsdl.org>

  This software is provided 'as-is', without any express or implied
  warranty.  In no event will the authors be held liable for any damages
  arising from the use of this software.
*/

#include "SDL_events_c.h"

int SDL_SendKeyboardKey(unsigned char state, int scancode, int sym) {
    SDL_Event event;
    event.type = (state == 1) ? SDL_KEYDOWN : SDL_KEYUP;
    event.key.timestamp = 0;
    event.key.windowID = 1;
    event.key.state = state;
    event.key.repeat = 0;
    event.key.keysym.scancode = scancode;
    event.key.keysym.sym = sym;
    event.key.keysym.mod = 0;
    
    return SDL_PushEvent(&event);
}

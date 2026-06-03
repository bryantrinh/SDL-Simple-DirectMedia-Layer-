#ifndef SDL_events_c_h
#define SDL_events_c_h

#include <stddef.h>

typedef enum {
    SDL_FIRSTEVENT = 0,
    SDL_QUIT = 0x100,
    SDL_WINDOWEVENT = 0x200,
    SDL_KEYDOWN = 0x300,
    SDL_KEYUP,
    SDL_MOUSEMOTION = 0x400,
    SDL_MOUSEBUTTONDOWN,
    SDL_MOUSEBUTTONUP,
    SDL_LASTEVENT = 0xFFFF
} SDL_EventType;

typedef struct SDL_Keysym {
    int scancode;
    int sym;
    unsigned short mod;
} SDL_Keysym;

typedef struct SDL_KeyboardEvent {
    unsigned int type;
    unsigned int timestamp;
    unsigned int windowID;
    unsigned char state;
    unsigned char repeat;
    unsigned char padding2;
    unsigned char padding3;
    SDL_Keysym keysym;
} SDL_KeyboardEvent;

typedef struct SDL_MouseMotionEvent {
    unsigned int type;
    unsigned int timestamp;
    unsigned int windowID;
    unsigned int which;
    unsigned int state;
    int x;
    int y;
    int xrel;
    int yrel;
} SDL_MouseMotionEvent;

typedef struct SDL_MouseButtonEvent {
    unsigned int type;
    unsigned int timestamp;
    unsigned int windowID;
    unsigned int which;
    unsigned char button;
    unsigned char state;
    unsigned char clicks;
    unsigned char padding1;
    int x;
    int y;
} SDL_MouseButtonEvent;

typedef union SDL_Event {
    unsigned int type;
    SDL_KeyboardEvent key;
    SDL_MouseMotionEvent motion;
    SDL_MouseButtonEvent button;
    unsigned char padding[56];
} SDL_Event;

typedef enum {
    SDL_ADDEVENT,
    SDL_PEEKEVENT,
    SDL_GETEVENT
} SDL_eventaction;

int SDL_PushEvent(SDL_Event *event);
int SDL_PollEvent(SDL_Event *event);
int SDL_PeepEvents(SDL_Event *events, int numevents, SDL_eventaction action, unsigned int minType, unsigned int maxType);
void SDL_PumpEvents(void);

// For testing purposes
void SDL_ClearEventQueue(void);
int SDL_GetEventQueueSize(void);

// Input sending functions
int SDL_SendMouseMotion(void *window, unsigned int mouseID, int relative, int x, int y);
int SDL_SendMouseButton(void *window, unsigned int mouseID, unsigned char button, unsigned char state, int x, int y);
int SDL_SendKeyboardKey(unsigned char state, int scancode, int sym);

#endif // SDL_events_c_h

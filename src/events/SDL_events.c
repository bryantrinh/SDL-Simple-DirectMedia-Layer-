/*
  Simple DirectMedia Layer
  Copyright (C) 1997-2026 Sam Lantinga <slouken@libsdl.org>

  This software is provided 'as-is', without any express or implied
  warranty.  In no event will the authors be held liable for any damages
  arising from the use of this software.
*/

#include "SDL_events_c.h"
#include <string.h>

#define SDL_MAX_EVENTS 256

static SDL_Event s_event_queue[SDL_MAX_EVENTS];
static int s_queue_head = 0;
static int s_queue_tail = 0;
static int s_queue_size = 0;

void SDL_ClearEventQueue(void) {
    s_queue_head = 0;
    s_queue_tail = 0;
    s_queue_size = 0;
    memset(s_event_queue, 0, sizeof(s_event_queue));
}

int SDL_GetEventQueueSize(void) {
    return s_queue_size;
}

int SDL_PushEvent(SDL_Event *event) {
    if (!event) return -1;

    // Coalescing Mouse Motion Events
    if (event->type == SDL_MOUSEMOTION) {
        if (s_queue_size > 0) {
            int last_idx = (s_queue_tail - 1 + SDL_MAX_EVENTS) % SDL_MAX_EVENTS;
            SDL_Event *last_event = &s_event_queue[last_idx];
            if (last_event->type == SDL_MOUSEMOTION && 
                last_event->motion.windowID == event->motion.windowID && 
                last_event->motion.which == event->motion.which) {
                // Coalesce: Update coordinates and aggregate relative motion values
                last_event->motion.x = event->motion.x;
                last_event->motion.y = event->motion.y;
                last_event->motion.xrel += event->motion.xrel;
                last_event->motion.yrel += event->motion.yrel;
                last_event->motion.timestamp = event->motion.timestamp;
                return 1; // Coalesced successfully, event queue size unchanged
            }
        }
    }

    // Queue Overflow Protection: degrade gracefully by dropping if full
    if (s_queue_size >= SDL_MAX_EVENTS) {
        return 0; // SDL_PushEvent returns 0 on dropped or error
    }

    // Push event to queue
    s_event_queue[s_queue_tail] = *event;
    s_queue_tail = (s_queue_tail + 1) % SDL_MAX_EVENTS;
    s_queue_size++;
    return 1;
}

int SDL_PeepEvents(SDL_Event *events, int numevents, SDL_eventaction action, unsigned int minType, unsigned int maxType) {
    int count = 0;
    int size = s_queue_size;

    // Temporary queue array to handle queue restructuring
    static SDL_Event temp_queue[SDL_MAX_EVENTS];
    int temp_tail = 0;

    for (int i = 0; i < size && count < numevents; i++) {
        int idx = (s_queue_head + i) % SDL_MAX_EVENTS;
        SDL_Event *ev = &s_event_queue[idx];
        if (ev->type >= minType && ev->type <= maxType) {
            if (events) {
                events[count] = *ev;
            }
            count++;
        }
    }

    if (action == SDL_GETEVENT && count > 0) {
        int extracted = 0;
        for (int i = 0; i < s_queue_size; i++) {
            int idx = (s_queue_head + i) % SDL_MAX_EVENTS;
            SDL_Event *ev = &s_event_queue[idx];
            if (ev->type >= minType && ev->type <= maxType && extracted < count) {
                extracted++;
                // Skip this event (effectively removing it)
            } else {
                temp_queue[temp_tail] = *ev;
                temp_tail++;
            }
        }
        // Copy remaining back to core queue structure
        s_queue_head = 0;
        s_queue_tail = temp_tail;
        s_queue_size = temp_tail;
        for (int i = 0; i < temp_tail; i++) {
            s_event_queue[i] = temp_queue[i];
        }
    }

    return count;
}

int SDL_PollEvent(SDL_Event *event) {
    if (s_queue_size == 0) return 0;
    
    if (event) {
        *event = s_event_queue[s_queue_head];
    }
    s_queue_head = (s_queue_head + 1) % SDL_MAX_EVENTS;
    s_queue_size--;
    return 1;
}

void SDL_PumpEvents(void) {
    // OS level pump events - mock does nothing
}

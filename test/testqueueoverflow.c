#include "../src/events/SDL_events_c.h"
#include <stdio.h>
#include <assert.h>
#include <sys/time.h>

double get_time_ms(void) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (double)tv.tv_sec * 1000.0 + (double)tv.tv_usec / 1000.0;
}

int main(void) {
    printf("Starting SDL Event Queue Coalescing and Overflow Test...\n");
    SDL_ClearEventQueue();

    double start_time = get_time_ms();

    // 1. Simulates a high-frequency input stream
    // Push 10,000 mouse motion events
    int last_x = 0;
    int last_y = 0;
    for (int i = 0; i < 10000; i++) {
        int x = i * 2;
        int y = i * 3;
        int res = SDL_SendMouseMotion(NULL, 1, 0, x, y);
        assert(res == 1);
        last_x = x;
        last_y = y;
    }

    // Assert that the total number of events is significantly reduced
    int q_size_after_motion = SDL_GetEventQueueSize();
    printf("Queue size after 10,000 mouse motions: %d (expected: 1)\n", q_size_after_motion);
    assert(q_size_after_motion == 1);

    // Push 100 keyboard events (alternating KEYDOWN and KEYUP)
    for (int i = 0; i < 50; i++) {
        int res_down = SDL_SendKeyboardKey(1, i, i + 1000);
        int res_up = SDL_SendKeyboardKey(0, i, i + 1000);
        assert(res_down == 1);
        assert(res_up == 1);
    }

    // Push mouse click events to verify they are not dropped or coalesced
    int res_click_down = SDL_SendMouseButton(NULL, 1, 1, 1, 100, 200);
    int res_click_up = SDL_SendMouseButton(NULL, 1, 1, 0, 100, 200);
    assert(res_click_down == 1);
    assert(res_click_up == 1);

    int total_q_size = SDL_GetEventQueueSize();
    printf("Total queue size after keyboard and click events: %d (expected: 103)\n", total_q_size);
    assert(total_q_size == 103);

    // 2. Poll and verify events
    SDL_Event ev;
    
    // Poll the coalesced mouse motion event first
    int polled = SDL_PollEvent(&ev);
    assert(polled == 1);
    assert(ev.type == SDL_MOUSEMOTION);
    assert(ev.motion.x == last_x);
    assert(ev.motion.y == last_y);
    printf("Coalesced mouse motion verified: final pos (%d, %d)\n", ev.motion.x, ev.motion.y);

    // Poll the 100 keyboard events and assert they are in the correct order
    for (int i = 0; i < 50; i++) {
        polled = SDL_PollEvent(&ev);
        assert(polled == 1);
        assert(ev.type == SDL_KEYDOWN);
        assert(ev.key.state == 1);
        assert(ev.key.keysym.scancode == i);
        
        polled = SDL_PollEvent(&ev);
        assert(polled == 1);
        assert(ev.type == SDL_KEYUP);
        assert(ev.key.state == 0);
        assert(ev.key.keysym.scancode == i);
    }
    printf("All 100 keyboard events verified in correct order.\n");

    // Poll the mouse click events
    polled = SDL_PollEvent(&ev);
    assert(polled == 1);
    assert(ev.type == SDL_MOUSEBUTTONDOWN);
    assert(ev.button.state == 1);

    polled = SDL_PollEvent(&ev);
    assert(polled == 1);
    assert(ev.type == SDL_MOUSEBUTTONUP);
    assert(ev.button.state == 0);
    printf("Mouse click events verified without dropping or coalescing.\n");

    // Queue should now be empty
    assert(SDL_GetEventQueueSize() == 0);

    // Test Queue Overflow Protection
    // Fill the queue up to maximum size (256)
    for (int i = 0; i < 256; i++) {
        int res = SDL_SendKeyboardKey(1, i, i + 1000);
        assert(res == 1);
    }
    assert(SDL_GetEventQueueSize() == 256);

    // Attempting to push one more event should fail (return 0) due to queue overflow protection
    int overflow_res = SDL_SendKeyboardKey(1, 999, 999);
    assert(overflow_res == 0);
    assert(SDL_GetEventQueueSize() == 256);
    printf("Queue overflow protection verified successfully.\n");

    double end_time = get_time_ms();
    double duration = end_time - start_time;
    printf("Test finished successfully in %.2f ms (latency per event is sub-millisecond).\n", duration / 10100.0);
    assert((duration / 10100.0) < 1.0);

    printf("TESTS PASSED SUCCESSFULLY!\n");
    return 0;
}

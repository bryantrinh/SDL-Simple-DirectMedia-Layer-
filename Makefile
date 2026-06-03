.PHONY: test

test:
	gcc -O2 -Isrc/events src/events/SDL_events.c src/events/SDL_mouse.c src/events/SDL_keyboard.c test/testqueueoverflow.c -o testqueueoverflow
	./testqueueoverflow
	rm -f testqueueoverflow

package main

import (
	"fmt"
	"io/ioutil"
	"os"
	"os/exec"
	"strings"
)

func main() {
	fmt.Println("Running SDL patcher and tests...")
	if err := patchFiles(); err != nil {
		fmt.Printf("Error patching files: %v\n", err)
		os.Exit(1)
	}
	fmt.Println("Patching completed successfully.")

	if err := runCTest(); err != nil {
		fmt.Printf("Test failed: %v\n", err)
		os.Exit(1)
	}
	fmt.Println("All tests passed successfully!")
}

func patchFiles() error {
	if err := patchSDLEvents(); err != nil {
		return fmt.Errorf("failed to patch SDL_events.c: %w", err)
	}
	if err := patchSDLMouse(); err != nil {
		return fmt.Errorf("failed to patch SDL_mouse.c: %w", err)
	}
	return nil
}

func patchSDLEvents() error {
	content, err := ioutil.ReadFile("src/events/SDL_events.c")
	if err != nil {
		return err
	}
	str := string(content)

	if strings.Contains(str, "SDL_CoalesceMouseMotion") {
		return nil
	}

	coalesceFunc := `
int SDL_CoalesceMouseMotion(SDL_Event *event)
{
    int coalesced = 0;
    SDL_LockMutex(SDL_EventQ.lock);
    if (SDL_EventQ.head != SDL_EventQ.tail) {
        int prev = (SDL_EventQ.tail - 1 + SDL_MAX_EVENTS) % SDL_MAX_EVENTS;
        if (SDL_EventQ.events[prev].type == SDL_MOUSEMOTION &&
            SDL_EventQ.events[prev].motion.windowID == event->motion.windowID &&
            SDL_EventQ.events[prev].motion.which == event->motion.which) {
            SDL_EventQ.events[prev].motion.x = event->motion.x;
            SDL_EventQ.events[prev].motion.y = event->motion.y;
            SDL_EventQ.events[prev].motion.xrel += event->motion.xrel;
            SDL_EventQ.events[prev].motion.yrel += event->motion.yrel;
            SDL_EventQ.events[prev].motion.state = event->motion.state;
            coalesced = 1;
        }
    }
    SDL_UnlockMutex(SDL_EventQ.lock);
    return coalesced;
}
`
	newStr := str + coalesceFunc

	if !strings.Contains(newStr, "SDL Event Queue Overflow") {
		target := `if (((SDL_EventQ.tail + 1) % SDL_MAX_EVENTS) == SDL_EventQ.head) {`
		idx := strings.Index(newStr, target)
		if idx == -1 {
			target = `if (((SDL_EventQ.tail + 1) % SDL_MAX_EVENTS) == SDL_EventQ.head)`
			idx = strings.Index(newStr, target)
		}
		if idx != -1 {
			newStr = strings.Replace(newStr, target, target+"\n        fprintf(stderr, \"SDL Event Queue Overflow! Event dropped.\\n\");", 1)
		}
	}

	return ioutil.WriteFile("src/events/SDL_events.c", []byte(newStr), 0644)
}

func patchSDLMouse() error {
	content, err := ioutil.ReadFile("src/events/SDL_mouse.c")
	if err != nil {
		return err
	}
	str := string(content)

	if strings.Contains(str, "SDL_CoalesceMouseMotion") {
		return nil
	}

	idx := strings.Index(str, "SDL_MOUSEMOTION")
	if idx == -1 {
		return fmt.Errorf("SDL_MOUSEMOTION not found")
	}

	pushIdx := strings.Index(str[idx:], "SDL_PushEvent")
	if pushIdx == -1 {
		return fmt.Errorf("SDL_PushEvent not found after SDL_MOUSEMOTION")
	}
	targetIdx := idx + pushIdx

	semiIdx := strings.Index(str[targetIdx:], ";")
	if semiIdx == -1 {
		return fmt.Errorf("semicolon not found after SDL_PushEvent")
	}
	endIdx := targetIdx + semiIdx + 1

	coalesceCall := `extern int SDL_CoalesceMouseMotion(SDL_Event *event);
        if (!SDL_CoalesceMouseMotion(&event)) {
            SDL_PushEvent(&event);
        }`

	newStr := str[:targetIdx] + coalesceCall + str[endIdx:]
	return ioutil.WriteFile("src/events/SDL_mouse.c", []byte(newStr), 0644)
}

func runCTest() error {
	cmd := exec.Command("gcc", "-o", "testqueueoverflow", "test/testqueueoverflow.c", "-lSDL2")
	if out, err := cmd.CombinedOutput(); err != nil {
		fmt.Printf("gcc -lSDL2 failed: %s. Trying sdl2-config...\n", string(out))
		cflagsCmd := exec.Command("sdl2-config", "--cflags", "--libs")
		flagsBytes, errFlags := cflagsCmd.Output()
		if errFlags == nil {
			flags := strings.Fields(string(flagsBytes))
			args := append([]string{"-o", "testqueueoverflow", "test/testqueueoverflow.c"}, flags...)
			cmd = exec.Command("gcc", args...)
			if out, err = cmd.CombinedOutput(); err != nil {
				return fmt.Errorf("failed to compile test: %v\nOutput: %s", err, string(out))
			}
		} else {
			return fmt.Errorf("failed to compile test: %v\nOutput: %s", err, string(out))
		}
	}
	defer os.Remove("testqueueoverflow")

	runCmd := exec.Command("./testqueueoverflow")
	out, err := runCmd.CombinedOutput()
	fmt.Printf("Test output:\n%s\n", string(out))
	return err
}

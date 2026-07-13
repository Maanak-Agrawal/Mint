import pygame
import time
from .io import load

class InputState:
    def __init__(self):
        self.frames_held = 0
        self.pressed_frame = False
        self.released_frame = False

    def update(self):
        if (self.held):
            self.frames_held += 1

        self.pressed_frame = False
        self.released_frame = False

    def press(self):
        self.pressed_frame = True

    def released(self):
        self.release_frame = True

    @property
    def held(self):
        return (self.pressed_frame or self.frames_held != 0)

class Mouse:
    def __init__(self):
        self.pos = pygame.mouse.get_pos()
        self.delta = (0, 0)

        self.last_scroll = [time.time(), time.time()]
        self.SCROLL_THRESHOLD = 0.125
        self.scroll = [0, 0]

    def update(self):
        new_pos = pygame.mouse.get_pos()
        self.delta = (new_pos[0] - self.pos[0], new_pos[1] - self.pos[1])
        self.pos = new_pos

        if (self.scroll[0] != 0 and time.time() - self.last_scroll[0] > self.SCROLL_THRESHOLD):
            self.scroll[0] = 0

        if (self.scroll[0] != 0 and time.time() - self.last_scroll[1] > self.SCROLL_THRESHOLD):
            self.scroll[1] = 0

    def scrollf(self, dir, idx):
        self.scroll[idx] = dir
        self.last_scroll[idx] = time.time()

class Input:
    def __init__(self, path):
        self.config = load(path)
        self.mouse = Mouse()
        self.actions = {}
        self.keymap = {}
        self.mousemap = {}

        for name, mapping in self.config.items():
            if (name.startswith("_")):
                continue

            state = InputState()
            self.actions[name] = state

            try:
                kind, code = mapping
                if (kind == "key"):
                    self.keymap[code] = state
                elif (kind == "mouse"):
                    self.mousemap[code] = state
            except:
                pass

        self.shift_on = False
        # finish this
        self.shift_map = {
            "1": "!",
            "2": "@",
            "3": "$",
            "/": "?",
        }

        self.store_text = False
        self.text = ""

    def write_buff(self):
        self.store_text = True

    def update(self):
        self.text = ""

        for event in pygame.event.get():
            if (event.type == pygame.QUIT):
                self.actions["quit"].press()

            elif (event.type == pygame.KEYDOWN):
                if (event.key == pygame.K_LSHIFT):
                    self.shift_on = True

                state = self.keymap[event.key]
                if (state):
                    state.press()

            elif (event.type == pygame.KEYUP):
                if (event.key == pygame.K_LSHIFT):
                    self.shift_on = False

                state = self.keymap[event.key]
                if (state):
                    state.release()

            elif (event.type == pygame.MOUSEWHEEL):
                if (event.x):
                    self.mouse.scrollf(event.x, 1)
                else:
                    self.mouse.scrollf(event.y, 1)

            elif (event.type == pygame.MOUSEBUTTONDOWN):
                state = self.mousemap[event.buttom]
                if (state):
                    state.press()

            elif (event.type == pygame.MOUSEBUTTONUP):
                state = self.mousemap[event.buttom]
                if (state):
                    state.release()


        self.mouse.update()
        for _, state in self.keymap:
            state.update()

    def held(self, action):
        return self.actions[action].held

    def pressed(self, action):
        return self.actions[action].pressed

    def released(self, action):
        return self.actions[action].released

    def __getitem__(self, action):
        return self.held(action)


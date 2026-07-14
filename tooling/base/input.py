import pygame
import time
from .jsonio import load

# Config values are names from these tables, e.g. "quit": "escape"
KEYS = {
    "backspace": pygame.K_BACKSPACE,
    "tab": pygame.K_TAB,
    "return": pygame.K_RETURN,
    "escape": pygame.K_ESCAPE,
    "space": pygame.K_SPACE,
    "exclaim": pygame.K_EXCLAIM,
    "quotedbl": pygame.K_QUOTEDBL,
    "hash": pygame.K_HASH,
    "dollar": pygame.K_DOLLAR,
    "percent": pygame.K_PERCENT,
    "ampersand": pygame.K_AMPERSAND,
    "quote": pygame.K_QUOTE,
    "leftparen": pygame.K_LEFTPAREN,
    "rightparen": pygame.K_RIGHTPAREN,
    "asterisk": pygame.K_ASTERISK,
    "plus": pygame.K_PLUS,
    "comma": pygame.K_COMMA,
    "minus": pygame.K_MINUS,
    "period": pygame.K_PERIOD,
    "slash": pygame.K_SLASH,
    "0": pygame.K_0,
    "1": pygame.K_1,
    "2": pygame.K_2,
    "3": pygame.K_3,
    "4": pygame.K_4,
    "5": pygame.K_5,
    "6": pygame.K_6,
    "7": pygame.K_7,
    "8": pygame.K_8,
    "9": pygame.K_9,
    "colon": pygame.K_COLON,
    "semicolon": pygame.K_SEMICOLON,
    "less": pygame.K_LESS,
    "equals": pygame.K_EQUALS,
    "greater": pygame.K_GREATER,
    "question": pygame.K_QUESTION,
    "at": pygame.K_AT,
    "leftbracket": pygame.K_LEFTBRACKET,
    "backslash": pygame.K_BACKSLASH,
    "rightbracket": pygame.K_RIGHTBRACKET,
    "caret": pygame.K_CARET,
    "underscore": pygame.K_UNDERSCORE,
    "backquote": pygame.K_BACKQUOTE,
    "a": pygame.K_a,
    "b": pygame.K_b,
    "c": pygame.K_c,
    "d": pygame.K_d,
    "e": pygame.K_e,
    "f": pygame.K_f,
    "g": pygame.K_g,
    "h": pygame.K_h,
    "i": pygame.K_i,
    "j": pygame.K_j,
    "k": pygame.K_k,
    "l": pygame.K_l,
    "m": pygame.K_m,
    "n": pygame.K_n,
    "o": pygame.K_o,
    "p": pygame.K_p,
    "q": pygame.K_q,
    "r": pygame.K_r,
    "s": pygame.K_s,
    "t": pygame.K_t,
    "u": pygame.K_u,
    "v": pygame.K_v,
    "w": pygame.K_w,
    "x": pygame.K_x,
    "y": pygame.K_y,
    "z": pygame.K_z,
    "delete": pygame.K_DELETE,
    "capslock": pygame.K_CAPSLOCK,
    "f1": pygame.K_F1,
    "f2": pygame.K_F2,
    "f3": pygame.K_F3,
    "f4": pygame.K_F4,
    "f5": pygame.K_F5,
    "f6": pygame.K_F6,
    "f7": pygame.K_F7,
    "f8": pygame.K_F8,
    "f9": pygame.K_F9,
    "f10": pygame.K_F10,
    "f11": pygame.K_F11,
    "f12": pygame.K_F12,
    "f13": pygame.K_F13,
    "f14": pygame.K_F14,
    "f15": pygame.K_F15,
    "printscreen": pygame.K_PRINTSCREEN,
    "scrolllock": pygame.K_SCROLLLOCK,
    "pause": pygame.K_PAUSE,
    "insert": pygame.K_INSERT,
    "home": pygame.K_HOME,
    "pageup": pygame.K_PAGEUP,
    "end": pygame.K_END,
    "pagedown": pygame.K_PAGEDOWN,
    "right": pygame.K_RIGHT,
    "left": pygame.K_LEFT,
    "down": pygame.K_DOWN,
    "up": pygame.K_UP,
    "numlock": pygame.K_NUMLOCKCLEAR,
    "kp_divide": pygame.K_KP_DIVIDE,
    "kp_multiply": pygame.K_KP_MULTIPLY,
    "kp_minus": pygame.K_KP_MINUS,
    "kp_plus": pygame.K_KP_PLUS,
    "kp_enter": pygame.K_KP_ENTER,
    "kp_1": pygame.K_KP_1,
    "kp_2": pygame.K_KP_2,
    "kp_3": pygame.K_KP_3,
    "kp_4": pygame.K_KP_4,
    "kp_5": pygame.K_KP_5,
    "kp_6": pygame.K_KP_6,
    "kp_7": pygame.K_KP_7,
    "kp_8": pygame.K_KP_8,
    "kp_9": pygame.K_KP_9,
    "kp_0": pygame.K_KP_0,
    "kp_period": pygame.K_KP_PERIOD,
    "kp_equals": pygame.K_KP_EQUALS,
    "lctrl": pygame.K_LCTRL,
    "lshift": pygame.K_LSHIFT,
    "lalt": pygame.K_LALT,
    "lgui": pygame.K_LGUI,
    "rctrl": pygame.K_RCTRL,
    "rshift": pygame.K_RSHIFT,
    "ralt": pygame.K_RALT,
    "rgui": pygame.K_RGUI,
}

MOUSE = {
    "mouse_left": pygame.BUTTON_LEFT,
    "mouse_middle": pygame.BUTTON_MIDDLE,
    "mouse_right": pygame.BUTTON_RIGHT,
    "scroll_up": pygame.BUTTON_WHEELUP,
    "scroll_down": pygame.BUTTON_WHEELDOWN,
}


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

    def release(self):
        self.released_frame = True
        self.frames_held = 0

    @property
    def pressed(self):
        return self.pressed_frame

    @property
    def released(self):
        return self.released_frame

    @property
    def held(self):
        return self.pressed_frame or self.frames_held != 0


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

        if (self.scroll[1] != 0 and time.time() - self.last_scroll[1] > self.SCROLL_THRESHOLD):
            self.scroll[1] = 0

    def scrollf(self, dir, idx):
        self.scroll[idx] = dir
        self.last_scroll[idx] = time.time()

    @property
    def screen_pos(self):
        return (self.pos[0] // 2, self.pos[1] // 2)


class Input:
    def __init__(self, path):
        self.config = load(path)
        self.mouse = Mouse()
        self.actions = {}
        self.keymap = {}
        self.mousemap = {}

        for name, binding in self.config.items():
            if (name.startswith("_") or not isinstance(binding, str)):
                continue

            state = InputState()
            if (binding in KEYS):
                self.keymap.setdefault(KEYS[binding], []).append(state)
            elif (binding in MOUSE):
                self.mousemap.setdefault(MOUSE[binding], []).append(state)
            else:
                continue

            self.actions[name] = state

        self.shift_on = False
        self.shift_map = {
            "1": "!",
            "2": "@",
            "3": "$",
            "/": "?",
        }

        self.store_text = False
        self.box = None
        self.base_wait = 1
        self.delete_frame_wait = 1
        self.delete_waitr = 0

    def write_buff_toggle(self):
        self.store_text = not self.store_text

    def link_uibox(self, ui_box):
        self.box = ui_box

    def update(self, dt):
        self.mouse.update()
        for state in self.actions.values():
            state.update()

        for event in pygame.event.get():
            if (event.type == pygame.QUIT):
                state = self.actions.get("quit")
                if (state):
                    state.press()

            elif (event.type == pygame.KEYDOWN):
                if (event.key == pygame.K_LSHIFT):
                    self.shift_on = True

                for state in self.keymap.get(event.key, []):
                    state.press()

            elif (event.type == pygame.KEYUP):
                if (event.key == pygame.K_LSHIFT):
                    self.shift_on = False

                for state in self.keymap.get(event.key, []):
                    state.release()

            elif (event.type == pygame.MOUSEWHEEL):
                if (event.x):
                    self.mouse.scrollf(event.x, 1)
                else:
                    self.mouse.scrollf(event.y, 1)

            elif (event.type == pygame.MOUSEBUTTONDOWN):
                for state in self.mousemap.get(event.button, []):
                    state.press()

            elif (event.type == pygame.MOUSEBUTTONUP):
                for state in self.mousemap.get(event.button, []):
                    state.release()

            elif (event.type == pygame.TEXTINPUT):
                if (self.store_text and self.box is not None):
                    self.box.write_buffer(event.text)

        if (self.store_text and self.box is not None):
            if (self.held("backspace")):
                self.delete_frame_wait /= 2
                if (self.delete_waitr <= 0):
                    self.delete_waitr = self.delete_frame_wait
                    self.box.del_buffer(1)
            else:
                self.delete_frame_wait = 1
                self.delete_waitr = 0

        self.delete_waitr -= dt

    def held(self, action):
        state = self.actions.get(action)
        return state.held if state else False

    def pressed(self, action):
        state = self.actions.get(action)
        return state.pressed if state else False

    def released(self, action):
        state = self.actions.get(action)
        return state.released if state else False

    def __getitem__(self, action):
        return self.held(action)

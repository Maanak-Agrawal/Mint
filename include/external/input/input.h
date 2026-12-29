#pragma once
#include"core/types.h"
#include"input/event.h"
#include"platform/time.h"
#include"data_structures/array.h"

typedef struct
{
    Key key;

    b8 down;
    b8 pressed;
    b8 released;

    Mint_Time seconds_held;
    u64 frames_held;
} Key_State;

typedef struct
{
    Button button;

    b8 down;
    b8 pressed;
    b8 released;

    Mint_Time seconds_held;
    u64 frames_held;
} Button_State;

// In the future; we will add more controller support. Im just focused on getting this process working right now haha.

/*
    Enables Event polling (if not already); exposes all event architecture on top of a heavier state based API for those who do not care for raw events.
    Certain events, such as window events, have to go through the raw event_poll(). input_poll() will by default only return those events, all other events can be found via other functions.

    Config is currently un-used. In the future, it will expose nicer API so that we can link an action -> an event
*/
void input_init(const char* config_path);
void input_shutdown(void);
void input_hotswap(void);
void input_update(void);


b8 input_window_close_requested(void);
Vec2 input_window_size(void); // returns size of window if no resize requested.
b8 input_window_focused(void);

Vec2 input_mouse_pos(void);
Vec2 input_mouse_scroll(void); // extend to have scroll persist across frames; currently acts as a trigger of sorts. Not too sure if this is necessary; not sure how glfw does this.
Vec2 input_mouse_delta(void);

b8 input_key_down(Key key);
b8 input_key_pressed(Key key);
b8 input_key_released(Key key);
u64 input_key_frames(Key key);
Mint_Time input_key_seconds(Key key);

b8 input_button_down(Button button);
b8 input_button_pressed(Button button);
b8 input_button_released(Button button);
u64 input_button_frames(Button button);
Mint_Time input_button_seconds(Button button);

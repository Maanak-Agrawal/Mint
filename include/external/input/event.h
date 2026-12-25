#pragma once
#include"core/types.h"
#include"math/vec2.h"
#include"window/window.h"

/*
    Goes through input logging since the two are tightly coupled.
    Raw Event processing; no convenience API such as key states.
    This will tell you what an event is, and give you basic information about what occured.
    Example ussage

*/

typedef enum
{
    MK_A,
    MK_B,
    MK_C,
    MK_D,
    MK_E,
    MK_F,
    MK_G,
    MK_H,
    MK_I,
    MK_J,
    MK_K,
    MK_L,
    MK_M,
    MK_N,
    MK_O,
    MK_P,
    MK_Q,
    MK_R,
    MK_S,
    MK_T,
    MK_U,
    MK_V,
    MK_W,
    MK_X,
    MK_Y,
    MK_Z,
    MK_0,
    MK_1,
    MK_2,
    MK_3,
    MK_4,
    MK_5,
    MK_6,
    MK_7,
    MK_8,
    MK_9,

    MK_SPACE,
    MK_BACKSPACE,
    MK_LSHIFT,
    MK_RSHIFT,

    MK_ESCAPE,
    MK_LCTRL,
    MK_RCTRL,
    MK_ENTER,
    MK_LSUPER, // cmd/windows keys
    MK_RSUPER,
    MK_LALT,
    MK_RALT,
    MK_TAB,
    MK_CAPS,

    MK_UP,
    MK_DOWN,
    MK_LEFT,
    MK_RIGHT,

    MK_INSERT,
    MK_DELETE,
    MK_HOME,
    MK_END,
    MK_PAGEUP,
    MK_PAGEDOWN,

    MK_MINUS,
    MK_EQUAL,
    MK_LEFT_BRACKET,
    MK_RIGHT_BRACKET,
    MK_SEMICOLON,
    MK_APOSTROPHE,
    MK_COMMA,
    MK_PERIOD,
    MK_SLASH,
    MK_BACKSLASH,
    MK_GRAVE,

    MK_F1,
    MK_F2,
    MK_F3,
    MK_F4,
    MK_F5,
    MK_F6,
    MK_F7,
    MK_F8,
    MK_F9,
    MK_F10,
    MK_F11,
    MK_F12,

    MK_COUNT
} Key;

typedef enum
{
    MOUSE_LEFT,
    MOUSE_RIGHT,
    MOUSE_MIDDLE,
    MOUSE_SIDE1,
    MOUSE_SIDE2,

    CONTROLLER_A,
    CONTROLLER_B,
    CONTROLLER_X,
    CONTROLLER_Y,

    MB_COUNT
} Button;

typedef enum
{
    JA_LEFT_X,
    JA_LEFT_Y,
    JA_RIGHT_X,
    JA_RIGHT_Y,
    JA_LEFT_TRIGGER,
    JA_RIGHT_TRIGGER,
} Joystick_Axis;

typedef enum
{
    E_KEY,
    E_BUTTON,
    E_MOUSE_MOVE,
    E_MOUSE_SCROLL,
    E_JOYSTICK,
    E_WINDOW_CLOSE,
    E_WINDOW_RESIZE,
    E_WINDOW_FOCUS
} Event_Type;

typedef enum
{
    INPUT_PRESS,
    INPUT_RELEASE,
    INPUT_REPEAT,
    INPUT_COUNT
} Input_Action;

typedef struct
{
    Key key;
    Input_Action action;
} Key_Event;

// Button struct in fututre, will most likely just be an enum with BUTTON_a, etc. for controller and LEFT/RIGHT/MIDDLE (plus side buttons)
// for mice. gonna just be an incramenting enum haha
typedef struct
{
    Button button;
    Input_Action action;
} Button_Event; // controller/mouse

typedef struct
{
    Vec2 pos;
} Mouse_Move_Event;

typedef struct
{
    Vec2 delta;
} Mouse_Scroll_Event;

typedef struct
{
    u8 controller;
    Joystick_Axis axis;
    f32 value;
} Joystick_Event;

typedef struct
{
    Vec2 size;
} Window_Resize_Event;

typedef struct
{
    b8 focused;
} Window_Focus_Event;

typedef struct
{
    Event_Type type;
    union
    {
        Key_Event key;
        Button_Event button;
        Mouse_Move_Event mouse_move;
        Mouse_Scroll_Event mouse_scroll;
        Joystick_Event joystick;
        Window_Resize_Event window_resize;
        Window_Focus_Event window_focus;
    };
} Event;

/*
    Enables event polling in general; allows event creation and everything via event poll. Stored internally
    Assumes a window has been created, and 
*/
void event_init(void);
void event_shutdown(void);

void event_attach_window(Mint_Window window);
void event_detach_window(void);

// Internally polls and stores all data.
void event_poll(void); 

// Gets next event in queue. Returns true whenever out is valid; false whenever it is not (zeros memory in this case).
b8 event_next(Event* out);

#include"input/event.h"
#include"input/log.h"
#include"data_structures/array.h"
#include"GLFW/glfw3.h"
#include "window/window.h"


/* THIS IS THE GLFW -> MINT CONVERSION LAYER. FOR ACTUAL CODE CONTINUE SCROLLING */
static Key glfw_to_mint_key(int key)
{
    switch (key)
    {
        case GLFW_KEY_A: return MK_A;
        case GLFW_KEY_B: return MK_B;
        case GLFW_KEY_C: return MK_C;
        case GLFW_KEY_D: return MK_D;
        case GLFW_KEY_E: return MK_E;
        case GLFW_KEY_F: return MK_F;
        case GLFW_KEY_G: return MK_G;
        case GLFW_KEY_H: return MK_H;
        case GLFW_KEY_I: return MK_I;
        case GLFW_KEY_J: return MK_J;
        case GLFW_KEY_K: return MK_K;
        case GLFW_KEY_L: return MK_L;
        case GLFW_KEY_M: return MK_M;
        case GLFW_KEY_N: return MK_N;
        case GLFW_KEY_O: return MK_O;
        case GLFW_KEY_P: return MK_P;
        case GLFW_KEY_Q: return MK_Q;
        case GLFW_KEY_R: return MK_R;
        case GLFW_KEY_S: return MK_S;
        case GLFW_KEY_T: return MK_T;
        case GLFW_KEY_U: return MK_U;
        case GLFW_KEY_V: return MK_V;
        case GLFW_KEY_W: return MK_W;
        case GLFW_KEY_X: return MK_X;
        case GLFW_KEY_Y: return MK_Y;
        case GLFW_KEY_Z: return MK_Z;
        case GLFW_KEY_0: return MK_0;
        case GLFW_KEY_1: return MK_1;
        case GLFW_KEY_2: return MK_2;
        case GLFW_KEY_3: return MK_3;
        case GLFW_KEY_4: return MK_4;
        case GLFW_KEY_5: return MK_5;
        case GLFW_KEY_6: return MK_6;
        case GLFW_KEY_7: return MK_7;
        case GLFW_KEY_8: return MK_8;
        case GLFW_KEY_9: return MK_9;
        case GLFW_KEY_SPACE: return MK_SPACE;
        case GLFW_KEY_BACKSPACE: return MK_BACKSPACE;
        case GLFW_KEY_LEFT_SHIFT: return MK_LSHIFT;
        case GLFW_KEY_RIGHT_SHIFT: return MK_RSHIFT;
        case GLFW_KEY_ESCAPE: return MK_ESCAPE;
        case GLFW_KEY_LEFT_CONTROL: return MK_LCTRL;
        case GLFW_KEY_RIGHT_CONTROL: return MK_RCTRL;
        case GLFW_KEY_ENTER: return MK_ENTER;
        case GLFW_KEY_LEFT_SUPER: return MK_LSUPER;
        case GLFW_KEY_RIGHT_SUPER: return MK_RSUPER;
        case GLFW_KEY_LEFT_ALT: return MK_LALT;
        case GLFW_KEY_RIGHT_ALT: return MK_RALT;
        case GLFW_KEY_TAB: return MK_TAB;
        case GLFW_KEY_CAPS_LOCK: return MK_CAPS;
        case GLFW_KEY_UP: return MK_UP;
        case GLFW_KEY_DOWN: return MK_DOWN;
        case GLFW_KEY_LEFT: return MK_LEFT;
        case GLFW_KEY_RIGHT: return MK_RIGHT;
        case GLFW_KEY_INSERT: return MK_INSERT;
        case GLFW_KEY_DELETE: return MK_DELETE;
        case GLFW_KEY_HOME: return MK_HOME;
        case GLFW_KEY_END: return MK_END;
        case GLFW_KEY_PAGE_UP: return MK_PAGEUP;
        case GLFW_KEY_PAGE_DOWN: return MK_PAGEDOWN;
        case GLFW_KEY_MINUS: return MK_MINUS;
        case GLFW_KEY_EQUAL: return MK_EQUAL;
        case GLFW_KEY_LEFT_BRACKET: return MK_LEFT_BRACKET;
        case GLFW_KEY_RIGHT_BRACKET: return MK_RIGHT_BRACKET;
        case GLFW_KEY_SEMICOLON: return MK_SEMICOLON;
        case GLFW_KEY_APOSTROPHE: return MK_APOSTROPHE;
        case GLFW_KEY_COMMA: return MK_COMMA;
        case GLFW_KEY_PERIOD: return MK_PERIOD;
        case GLFW_KEY_SLASH: return MK_SLASH;
        case GLFW_KEY_BACKSLASH: return MK_BACKSLASH;
        case GLFW_KEY_GRAVE_ACCENT: return MK_GRAVE;
        case GLFW_KEY_F1: return MK_F1;
        case GLFW_KEY_F2: return MK_F2;
        case GLFW_KEY_F3: return MK_F3;
        case GLFW_KEY_F4: return MK_F4;
        case GLFW_KEY_F5: return MK_F5;
        case GLFW_KEY_F6: return MK_F6;
        case GLFW_KEY_F7: return MK_F7;
        case GLFW_KEY_F8: return MK_F8;
        case GLFW_KEY_F9: return MK_F9;
        case GLFW_KEY_F10: return MK_F10;
        case GLFW_KEY_F11: return MK_F11;
        case GLFW_KEY_F12: return MK_F12;
        default: return MK_COUNT;
    }
}

static Input_Action glfw_to_input_action(int action)
{
    switch(action)
    {
        case GLFW_PRESS: return INPUT_PRESS;
        case GLFW_RELEASE: return INPUT_RELEASE;
        case GLFW_REPEAT: return INPUT_REPEAT;
        default: return INPUT_COUNT;
    }
}

static Button glfw_to_mouse_button(int button)
{
    switch(button)
    {
        case GLFW_MOUSE_BUTTON_LEFT: return MOUSE_LEFT;
        case GLFW_MOUSE_BUTTON_RIGHT: return MOUSE_RIGHT;
        case GLFW_MOUSE_BUTTON_MIDDLE: return MOUSE_MIDDLE;
        case GLFW_MOUSE_BUTTON_4: return MOUSE_SIDE1;
        case GLFW_MOUSE_BUTTON_5: return MOUSE_SIDE2;
    }

    return MB_COUNT;
}

/* ACTUAL CODE STARTS HERE :) */
static Array* event_queue;
static b8 initialized;
static Mint_Window attached_window;

// Default Callbacks:

#ifndef KEY_CALLBACK 
#define KEY_CALLBACK 
static void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    Key mk = glfw_to_mint_key(key);
    if (mk == MK_COUNT)
    {
        return;
    }
    Event e = (Event){0};
    e.type = E_KEY;
    e.key.key = mk;
    e.key.action = glfw_to_input_action(action);

    array_push(event_queue, &e);
}
#endif

#ifndef BUTTON_CALLBACK_CALLBACK 
#define BUTTON_CALLBACK_CALLBACK
static void button_callback(GLFWwindow* window, int button, int action, int mods)
{
    Button mint_button = glfw_to_mouse_button(button);

    if (mint_button == MB_COUNT)
    {
        return;
    }
    Event e = {0};

    e.type = E_BUTTON;
    e.button.button = mint_button;
    e.button.action = glfw_to_input_action(action);

    array_push(event_queue, &e);
}
#endif

#ifndef CURSOR_POSITION_CALLBACK 
#define CURSOR_POSITION_CALLBACK 
static void cursor_position_callback(GLFWwindow* window, double xpos, double ypos)
{
    Event e = {0};
    e.type = E_MOUSE_MOVE;
    e.mouse_move.pos = vec2(xpos, ypos);

    array_push(event_queue, &e);
}
#endif

#ifndef SCROLL_CALLBACK_CALLBACK 
#define SCROLL_CALLBACK_CALLBACK
static void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
    Event e = {0};
    e.type = E_MOUSE_SCROLL;
    e.mouse_scroll.delta = vec2(xoffset, yoffset);

    array_push(event_queue, &e);
}
#endif

#ifndef WINDOW_RESIZE_CALLBACK_CALLBACK 
#define WINDOW_RESIZE_CALLBACK_CALLBACK
static void window_resize_callback(GLFWwindow* window, int width, int height)
{
    Event e = {0};

    e.type = E_WINDOW_RESIZE;
    e.window_resize.size = vec2(width, height);

    array_push(event_queue, &e);
}
#endif

#ifndef WINDOW_CLOSE_CALLBACK_CALLBACK 
#define WINDOW_CLOSE_CALLBACK_CALLBACK
static void window_close_callback(GLFWwindow* window)
{
    Event e = {0};

    e.type = E_WINDOW_CLOSE;

    array_push(event_queue, &e);
}
#endif

void event_init(void)
{
    if (initialized)
    {
        return;
    }
    if (!mint_window_initialized())
    {
        INPUT_ERROR("Event API Initialization Failed. Requires Initialized Window API first.");
        return;
    }
    initialized = true;

    // Create Queue:
    event_queue = arr_create_reserve(Event, Array_Value, 256);

    // Attach to main window by default:
    event_attach_window(mint_window_main());
    INPUT_INFO("Event API Initialized");
}

void event_shutdown(void)
{
    if (!initialized)
    {
        return;
    }
    INPUT_INFO("Shutting down Event API");
    initialized = false;
    array_destroy(event_queue);
    event_queue = NULL;
}

void event_attach_window(Mint_Window window)
{
    if (!initialized)
    {
        INPUT_WARNING("Cannot attach window %i To unitialized Event API", window);
        return;
    }

    attached_window = window;
    GLFWwindow* glfw_window = mint_window_native_handle(window);

    glfwSetKeyCallback(glfw_window, key_callback);
    glfwSetCursorPosCallback(glfw_window, cursor_position_callback);
    glfwSetMouseButtonCallback(glfw_window, button_callback);
    glfwSetScrollCallback(glfw_window, scroll_callback);
    glfwSetWindowSizeCallback(glfw_window, window_resize_callback);
    glfwSetWindowCloseCallback(glfw_window, window_close_callback);

    INPUT_INFO("Attached window %i to Event API", window);
}

void event_detach_window(void)
{
    if (!initialized || attached_window < 0)
    {
        return;
    }
    GLFWwindow* glfw_window = mint_window_native_handle(attached_window);

    glfwSetKeyCallback(glfw_window, NULL);
    glfwSetCursorPosCallback(glfw_window, NULL);
    glfwSetMouseButtonCallback(glfw_window, NULL);
    glfwSetScrollCallback(glfw_window, NULL);
    glfwSetWindowSizeCallback(glfw_window, NULL);
    glfwSetWindowCloseCallback(glfw_window, NULL);

    attached_window = -1;
    INPUT_INFO("Detached all windows from Event API");
}

void event_poll(void)
{
    if (!initialized || attached_window < 0)
    {
        INPUT_WARNING("Cannot Poll Events on unitialized API or without attached window (%i).", attached_window);
        return;
    }
    glfwPollEvents();
}

b8 event_next(Event *out)
{
    if (!initialized)
    {
        INPUT_WARNING("Cannot get Next Event with Unitialized Event API");
        return false;
    }

    if (event_queue->length == 0)
    {
        *out = (Event){0};
        INPUT_WARNING("No remaining events. Try calling event_process first;");
        return false;

    }
    array_pop(event_queue, out);
    return true;
}

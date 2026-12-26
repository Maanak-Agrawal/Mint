#include"input/input.h"
#include "data_structures/hashmap.h"
#include "file_center/config.h"
#include "file_center/hotswap/hotswap.h"
#include"input/event.h"
#include"file_center/file_center.h"
#include"input/log.h"

typedef struct
{
    Key_State keys[MK_COUNT];
    Button_State buttons[MB_COUNT];

    Vec2 mouse_position;
    Vec2 mouse_delta;
    Vec2 mouse_scroll;

    Vec2 window_size;

    b8 window_focused;
    b8 window_close_requested;

    // I am not going to make all of this just yet since its more complex than I want right now.
    // These are going to be high-convenience things so that things are easier to modify and configure (e.g. player controls)
    Hashmap key_action;
    Hashmap button_action;
} Input_State;

static Input_State input;
static Config* input_config;

void input_init(const char* config_path)
{
    input_config = fc_config_load(config_path);
    if (input_config != NULL)
    {
        if (config_get_bool(input_config, "logging"))
        {
            mint_logger_register_channel(mint_default_logger(), MINT_LOG_INPUT, config_get_string(input_config, "log_level").chars);
        }

        #ifdef MINT_ENABLE_HOT_RELOAD
            String_View conf_path_sv = string_view_from_cstr(config_path);
            hotswap_register(&conf_path_sv, ASSET_TYPE_CONFIG);
        #endif
    }
    else
    {
        mint_logger_register_channel(mint_default_logger(), MINT_LOG_INPUT, "info");
    }

    event_init();
    INPUT_INFO("Input initialized");
}

void input_shutdown(void)
{
    event_shutdown();
    INPUT_INFO("Input shutdown");
}

void input_hotswap(void)
{
    if (input_config == NULL || !input_config->dirty)
    {
        return;
    }

    INPUT_INFO("Reloading Input Config");
    input_config->dirty = false;
    if (config_get_bool(input_config, "logging"))
    {
        mint_logger_set_level(MINT_LOG_INPUT, config_get_string(input_config, "log_level").chars);
    }
    else
    {
        mint_logger_disable_channel(MINT_LOG_INPUT);
    }
}

void input_update(void)
{
    for (u32 i = 0; i < MK_COUNT; i++)
    {
        input.keys[i].pressed = false;
        input.keys[i].released = false;
        if (input.keys[i].down)
        {
            input.keys[i].frames_held++;
            // Placeholder while we wait for DT.
            input.keys[i].seconds_held++;
        }
    }
    for (u32 i = 0; i < MB_COUNT; i++)
    {
        input.buttons[i].pressed = false;
        input.buttons[i].released = false;
        if (input.buttons[i].down)
        {
            input.buttons[i].frames_held++;
            // Placeholder while we wait for DT.
            input.buttons[i].seconds_held++;
        }
    }
    input.mouse_scroll= vec2(0.0f, 0.0f);
    input.mouse_delta = vec2(0.0f, 0.0f);

    event_poll();
    Event e = {0};
    while (event_next(&e))
    {
        switch(e.type)
        {
            case E_KEY:
            {
                Key_Event key = e.key;
                Key_State* state = &input.keys[key.key];
                state->key = key.key;
                switch (key.action)
                {
                    case INPUT_PRESS:
                        if (!state->down)
                        {
                            state->pressed = true;
                            state->frames_held = 0;
                            state->seconds_held = 0.0f;
                        }
                        state->down = true;
                        break;
                    case INPUT_REPEAT:
                        state->down = true;
                        state->frames_held++;
                        // DT
                        state->seconds_held++;
                        break;
                    case INPUT_RELEASE:
                        state->down = false;
                        state->released = true;
                        state->frames_held = 0;
                        state->seconds_held = 0.0f;
                        break;

                    default: break;
                }
                break;
            }
            case E_BUTTON:
            {
                Button_Event button = e.button;
                Button_State* state = &input.buttons[button.button];

                state->button = button.button;

                switch (button.action)
                {

                    case INPUT_PRESS:
                        if (!state->down)
                        {
                            state->pressed = true;
                            state->frames_held = 0;
                            state->seconds_held = 0.0f;
                        }
                        state->down = true;
                        break;
                    case INPUT_REPEAT:
                        state->down = true;
                        state->frames_held++;
                        // DT
                        state->seconds_held++;
                        break;
                    case INPUT_RELEASE:
                        state->down = false;
                        state->released = true;
                        state->frames_held = 0;
                        state->seconds_held = 0.0f;
                        break;
                    default: break;
                }
            }
            case E_MOUSE_MOVE:
            {
                Mouse_Move_Event move = e.mouse_move;
                Vec2 delta = vec2_sub(input.mouse_position, move.pos);
                input.mouse_delta = delta;
                input.mouse_position = move.pos;
                break;
            }
            case E_MOUSE_SCROLL:
            {
                input.mouse_scroll = e.mouse_scroll.delta;
                break;
            }
            case E_JOYSTICK:
            {
                INPUT_WARNING("Input does not currently support joystick based input.");
                break;
            }
            case E_WINDOW_CLOSE:
            {
                input.window_close_requested = true;
                break;
            }
            case E_WINDOW_RESIZE:
            {
                input.window_size = e.window_resize.size;
                break;
            }
            case E_WINDOW_FOCUS:
            {
                input.window_focused = e.window_focus.focused;
            }
        }
    }

}

b8 input_window_close_requested(void)
{
    return input.window_close_requested;
}

Vec2 input_window_size(void)
{
    return input.window_size;
}

b8 input_window_focused(void)
{
    return input.window_focused;
}

Vec2 input_mouse_pos(void)
{
    return input.mouse_position;
}

Vec2 input_mouse_scroll(void)
{
    return input.mouse_scroll;
}

Vec2 input_mouse_delta(void)
{
    return input.mouse_delta;
}

b8 input_key_down(Key key)
{
    return input.keys[key].down;
}

b8 input_key_pressed(Key key)
{
    return input.keys[key].pressed;
}

b8 input_key_released(Key key)
{
    return input.keys[key].released;
}

u64 input_key_frames(Key key)
{
    return input.keys[key].frames_held;
}

Mint_Time input_key_seconds(Key key)
{
    return input.keys[key].seconds_held;
}

b8 input_button_down(Button button)
{
    return input.buttons[button].down;
}

b8 input_button_pressed(Button button)
{
    return input.buttons[button].pressed;
}

b8 input_button_released(Button button)
{
    return input.buttons[button].released;
}

u64 input_button_frames(Button button)
{
    return input.buttons[button].frames_held;
}

Mint_Time input_button_seconds(Button button)
{
    return input.keys[button].seconds_held;
}

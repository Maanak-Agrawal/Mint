#include"core/frame.h"
#include"platform/time.h"

static u64 target_fps;
static u64 frame_count = 0;
static u64 frame_start_ns;
static u64 frame_previous_ns;
static f32 frame_dt;
static f32 frame_fps;
static b8 paused = false;
static b8 in_step = false;
static f32 time_scale = 1.0f;

#define alpha_smooth 0.5
#define sleep_buffer 2000000 

void mint_frame_start()
{
    Mint_Time now = mint_now();
    frame_start_ns = now;
    if (paused && !in_step)
    {
        frame_previous_ns = now - time_from_seconds(1.0f / target_fps);
        return;
    }
    Mint_Time frame_time_ns = (frame_start_ns - frame_previous_ns);
    frame_dt = time_to_s(frame_time_ns) * time_scale;

    f32 instant = (1.0f / frame_dt);

    frame_fps = frame_fps * (1.0f - alpha_smooth) + instant * alpha_smooth;
    frame_count++;
}

void mint_set_fps(u64 fps)
{
    target_fps = fps;
    frame_fps = (f32)fps;
}

void mint_frame_end()
{
    const Mint_Time target = 1000000000ULL / target_fps;
    Mint_Time elapsed = mint_now() - frame_start_ns;
    Mint_Time remaining = target - elapsed;
    while (remaining > sleep_buffer)
    {
        elapsed = mint_now() - frame_start_ns;
        if (elapsed >= target)
        {
            break;
        }

        remaining = target - elapsed;
        mint_sleep(remaining / 2);
    }

    while (mint_now() - frame_start_ns < target)
    { ; }

    b8 idle_pause = paused && !in_step;
    if (in_step)
    {
        in_step = false;
        paused = true;
    }
    if (!idle_pause)
    {
        frame_previous_ns = frame_start_ns;
    }
}

f32 mint_fps()
{
    return frame_fps;
}

f32 mint_dt()
{
    return frame_dt;
}

u64 mint_frame_count()
{
    return frame_count;
}

u8 mint_paused()
{
    return paused;
}

b8 mint_in_step()
{
    return in_step;
}

f32 mint_time_scale()
{
    return time_scale;
}

void mint_pause()
{
    paused = !paused;
}

void mint_step()
{
    in_step = true;
}

void mint_set_time_scale(f32 scale)
{
    time_scale = scale;
}

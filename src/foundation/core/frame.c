#include"core/frame.h"
#include"platform/time.h"

static u64 target_fps;
static u64 frame_count;
static u64 frame_start_ns;
static u64 frame_previous_ns;
static f32 frame_dt;
static f32 frame_fps;

#define alpha_smooth 0.5
#define sleep_buffer 2000000 

void mint_frame_start()
{
    frame_start_ns = mint_now();
    Mint_Time frame_time_ns = (frame_start_ns - frame_previous_ns);
    frame_dt = time_to_s(frame_time_ns);

    f32 instant = (1 / frame_dt);

    frame_fps = frame_fps * (1 - alpha_smooth) + instant * alpha_smooth;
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

    frame_previous_ns = frame_start_ns;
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

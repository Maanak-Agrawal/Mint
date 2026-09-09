#pragma once
#include"core/types.h"

void mint_set_fps(u64 fps);
void mint_frame_start();
void mint_frame_end();
f32 mint_dt();
f32 mint_fps();
u64 mint_frame_count();
u8 mint_paused();
b8 mint_in_step();
void mint_pause();
void mint_step();
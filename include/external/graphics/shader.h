#pragma once
#include "core/types.h"
#include "platform/file.h"

/*
 *  CPU-side shader asset: open vertex/fragment file handles plus a dirty flag.
 *  Owned and cached by File Center (shader_load). Graphics_Program reads the
 *  handles at compile time; dirty is cleared after a successful compile.
 */
typedef struct
{
    b8 dirty;
    Mint_File_Handle* vertex;
    Mint_File_Handle* fragment;
} Shader;

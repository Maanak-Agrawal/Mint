#pragma once
#include "core/types.h"
#include "platform/file.h"

typedef struct
{
    b8 dirty;
    Mint_File_Handle vertex;
    Mint_File_Handle fragment;
} Shader;

#pragma once
#include "core/types.h"
#include "platform/file.h"

typedef enum
{
    IMAGE_FORMAT_RGB,
    IMAGE_FORMAT_RGBA8,
} Image_Channels;

typedef struct
{
    Mint_File_Handle source;
    b8 dirty;
    u32 width;
    u32 height;
    Image_Channels channels;
    u8* bytes;
} Image;


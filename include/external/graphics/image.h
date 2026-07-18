#pragma once
#include "core/types.h"
#include "platform/file.h"

/*
 *  Decoded pixel layout for Image.bytes (used by File Center loaders and
 *  texture_create_img). Not wired into a live draw pipeline yet.
 */
typedef enum
{
    IMAGE_FORMAT_RGB,
    IMAGE_FORMAT_RGBA8,
} Image_Channels;

/*
 *  CPU image asset: source handle, dimensions, channel format, and pixel bytes.
 *  Owned and cached by File Center (image_load). GPU upload is via texture_*
 *  helpers; the image pipeline itself is still an empty stub.
 */
typedef struct
{
    Mint_File_Handle source;
    b8 dirty;
    u32 width;
    u32 height;
    Image_Channels channels;
    u8* bytes;
} Image;

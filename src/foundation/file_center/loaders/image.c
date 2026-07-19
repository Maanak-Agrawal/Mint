#include"file_center/loaders/image.h"
#include"file_center/file_center.h"
#include"file_center/log.h"
#include"core/memory.h"
#include"core/memory_context.h"
#include"allocators/freelist.h"
#include"allocators/generic_allocator.h"
#include"graphics/image.h"
#include"stb_image.h"

void* fc_make_image(String_View* key, void* user)
{
    (void)user;

    Mint_File_Handle* source = fc_file_load(key->chars, FILE_READ);
    if (source == NULL)
    {
        FILE_CENTER_ERROR("image_load: failed to open source for '%c'", key->chars);
        return NULL;
    }

    u64 size = file_size(*source);
    if (!file_seek(*source, 0, FILE_SEEK_BEGIN))
    {
        FILE_CENTER_ERROR("image_load: failed to seek '%c' to begin", key->chars);
        return NULL;
    }

    Generic_Allocator heap = memory_context.persistent_heap_generic;
    u8* buf = allocate_n(&heap, u8, size, MINT_ALLOCATION_NONE);
    if (buf == NULL)
    {
        FILE_CENTER_ERROR("image_load: failed to allocate read buffer (%u bytes)", size);
        return NULL;
    }

    u64 read = file_read(*source, buf, size);
    if (read != size)
    {
        generic_free(&heap, buf);
        FILE_CENTER_ERROR("image_load: short read (%u / %u)", read, size);
        return NULL;
    }

    int width = 0;
    int height = 0;
    int channels = 0;
    stbi_uc* pixels = stbi_load_from_memory(buf, (int)size, &width, &height, &channels, 0);
    generic_free(&heap, buf);

    if (pixels == NULL)
    {
        const char* reason = stbi_failure_reason();
        FILE_CENTER_ERROR("image_load: decode failed: %c", reason != NULL ? reason : "unknown");
        return NULL;
    }

    Image_Channels format;
    switch (channels)
    {
        case 3:
            format = IMAGE_FORMAT_RGB;
            break;
        case 4:
            format = IMAGE_FORMAT_RGBA8;
            break;
        default:
            stbi_image_free(pixels);
            FILE_CENTER_ERROR("image_load: unsupported channel count %i (need 3 or 4)", (i64)channels);
            return NULL;
    }

    Image* image = flallocate(memory_context.persistent_heap, Image, MINT_ALLOCATION_ZERO);
    if (image == NULL)
    {
        stbi_image_free(pixels);
        FILE_CENTER_ERROR("image_load: failed to allocate Image");
        return NULL;
    }

    image->source = *source;
    image->dirty = false;
    image->width = (u32)width;
    image->height = (u32)height;
    image->channels = format;
    image->bytes = pixels;
    FILE_CENTER_TRACE(
        "fc_make_image: '%c' %ux%u channels=%i",
        key->chars, (u64)image->width, (u64)image->height, (i64)channels
    );
    return image;
}

void fc_image_destroy(void* ptr)
{
    Image* image = (Image*)ptr;
    if (image == NULL)
    {
        return;
    }

    FILE_CENTER_TRACE(
        "fc_image_destroy: image=%p %ux%u channels=%i",
        image, (u64)image->width, (u64)image->height, (i64)image->channels
    );

    if (image->bytes != NULL)
    {
        stbi_image_free(image->bytes);
        image->bytes = NULL;
    }

    freelist_free(memory_context.persistent_heap, (b8*)image);
}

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
    if (key == NULL || key->chars == NULL)
    {
        FILE_CENTER_WARNING("fc_make_image: bad key %p", key);
        return NULL;
    }

    Mint_File_Handle* source = fc_file_load(key->chars, FILE_READ);
    if (source == NULL || !source->valid)
    {
        FILE_CENTER_WARNING("fc_make_image: failed to open source for '%c'", key->chars);
        return NULL;
    }

    u64 size = file_size(*source);
    FILE_CENTER_ASSERT(file_seek(*source, 0, FILE_SEEK_BEGIN), "image_load: failed to seek '%c' to begin", key->chars);

    Generic_Allocator heap = memory_context.persistent_heap_generic;
    u8* buf = allocate_n(&heap, u8, size, MINT_ALLOCATION_NONE);
    FILE_CENTER_ASSERT(buf != NULL, "image_load: failed to allocate read buffer (%u bytes)", size);

    u64 read = file_read(*source, buf, size);
    FILE_CENTER_ASSERT(read == size, "image_load: short read (%u / %u)", read, size);

    int width = 0;
    int height = 0;
    int channels = 0;
    stbi_uc* pixels = stbi_load_from_memory(buf, (int)size, &width, &height, &channels, 0);
    generic_free(&heap, buf);

    if (pixels == NULL)
    {
        const char* reason = stbi_failure_reason();
        FILE_CENTER_ASSERT(false, "image_load: decode failed: %c", reason != NULL ? reason : "unknown");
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
            FILE_CENTER_ASSERT(false, "image_load: unsupported channel count %i (need 3 or 4)", (i64)channels);
            return NULL;
    }

    Image* image = flallocate(memory_context.persistent_heap, Image, MINT_ALLOCATION_ZERO);
    FILE_CENTER_ASSERT(image != NULL, "image_load: failed to allocate Image");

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

void fc_image_destroy(void* ptr, b8 retain_pointer, b8 retain_resources)
{
    Image* image = (Image*)ptr;
    if (image == NULL)
    {
        return;
    }

    FILE_CENTER_TRACE("fc_image_destroy: retain_pointer=%u retain_resources=%u image=%p %ux%u channels=%i", retain_pointer, retain_resources, image, (u64)image->width, (u64)image->height, (i64)image->channels);

    if (!retain_resources && image->bytes != NULL)
    {
        stbi_image_free(image->bytes);
        image->bytes = NULL;
    }

    if (!retain_pointer)
    {
        freelist_free(memory_context.persistent_heap, (b8*)image);
    }
}

#include "graphics/gpu/imut_vbo.h"
#include"graphics/log.h"
#include <string.h>

IMut_VBO imut_vbo_create(const b8* data, const u64 size, const GLbitfield storage_flags, const GLbitfield mapping_flags)
{
    IMut_VBO vbo = (IMut_VBO){
        .size = size,
        .storage_flags = storage_flags,
        .mapping_flags = mapping_flags
    };

    glGenBuffers(1, &vbo.id);
    glBindBuffer(GL_ARRAY_BUFFER, vbo.id);

    glBufferStorage(GL_ARRAY_BUFFER, size, data, storage_flags);
    if (mapping_flags)
    {
        vbo.mapping = glMapBufferRange(GL_ARRAY_BUFFER, 0, size, mapping_flags);
        GRAPHICS_ASSERT(vbo.mapping != NULL, "glMapBufferRange failed for IMUT VBO %u with mappings %u", vbo.id, mapping_flags);
    }
    GRAPHICS_TRACE("Created IMUT VBO %u size=%u bytes mapping=%p", vbo.id, size, vbo.mapping);
    return vbo;
}

void imut_vbo_destroy(IMut_VBO* vbo)
{
    GRAPHICS_TRACE("Deleting IMUT VBO %u mapping=%p", (u64)vbo->id, vbo->mapping);
    glDeleteBuffers(1, &vbo->id);
}

void imut_vbo_bind(IMut_VBO* vbo)
{
    glBindBuffer(GL_ARRAY_BUFFER, vbo->id);
    GRAPHICS_TRACE("Bound IMUT VBO %u mapping=%p", (u64)vbo->id, vbo->mapping);
}

void imut_vbo_unbind()
{
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    GRAPHICS_TRACE("Unbound IMUT VBO");
}

void imut_vbo_resize(IMut_VBO* vbo, const u64 size)
{
    IMut_VBO new = imut_vbo_create(NULL, size, vbo->storage_flags, vbo->mapping_flags);
    imut_vbo_destroy(vbo);
    *vbo = new;

    glBindBuffer(GL_ARRAY_BUFFER, vbo->id);
}

void imut_vbo_upload(IMut_VBO* vbo, const u8* data, const u64 size, const u64 offset)
{
    GRAPHICS_ASSERT(vbo->mapping, "Cannot write to NULL Mapping in IMUT VBO %u", vbo->id);
    GRAPHICS_ASSERT(imut_vbo_fits(vbo, size + offset), "Cannot fit %u bytes %u bytes deep into IMUT VBO %u size=%u mapping=%p mapping_with_offset=%p", size, offset, vbo->id, vbo->size, vbo->mapping, (u8*)(vbo->mapping) + offset);

    memcpy((u8*)(vbo->mapping) + offset, data, size);
}

void imut_vbo_flush(IMut_VBO* vbo, const u64 size, const u64 offset)
{
    GRAPHICS_ASSERT(vbo->mapping, "Cannot write to NULL Mapping in IMUT VBO %u", vbo->id);
    GRAPHICS_ASSERT((vbo->mapping_flags & GL_MAP_FLUSH_EXPLICIT_BIT), "Cannot flush IMUT VBO without GL_MAP_FLUSH_EXPLICIT_BIT mapping. mapping=%u", vbo->id, vbo->mapping_flags);
    GRAPHICS_ASSERT(imut_vbo_fits(vbo, size + offset), "Cannot flush %u bytes %u bytes deep into IMUT VBO %u size=%u mapping=%%p mapping_with_offset=%p", size, offset, vbo->id, vbo->size, vbo->mapping, (u8*)(vbo->mapping) + offset);

    glBindBuffer(GL_ARRAY_BUFFER, vbo->id);
    glFlushMappedBufferRange(GL_ARRAY_BUFFER, offset, size);
}

b8 imut_vbo_fits(IMut_VBO* vbo, u64 size)
{
    return size <= vbo->size;
}

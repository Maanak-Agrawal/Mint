#include"graphics/gpu/ebo.h"
#include"core/logger.h"

EBO ebo_create(const void* data, u32 size, u32 usage)
{
    EBO ebo = (EBO){0};

    glGenBuffers(1, &ebo.id);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo.id);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, size, data, usage);

    ebo.count = (size / sizeof(u32));

    GRAPHICS_LOG(
        "Created EBO %u\n\tCount: %u",
        (u64)ebo.id,
        ebo.count
    );
    return ebo;
}

void ebo_destroy(EBO* ebo)
{
    if (ebo == NULL)
    {
        return;
    }

    GRAPHICS_LOG("Deleting EBO %u", (u64)ebo->id);
    glDeleteBuffers(1, &ebo->id);
}

void ebo_bind(EBO* ebo)
{
    if (ebo == NULL)
    {
        return;
    }
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo->id);
    GRAPHICS_LOG("Bound EBO %u", (u64)ebo->id);
}

void ebo_unbind()
{
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    GRAPHICS_LOG("Unbound EBO");
}


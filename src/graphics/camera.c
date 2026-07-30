#include"graphics/camera.h"

Camera camera_create(Vec2 pos, f32 zoom)
{
    return (Camera){.pos = pos, .zoom = zoom};
}

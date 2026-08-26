#version 330 core

layout (location = 0) in vec2 vertex;

layout (location = 1) in int instance_depth;
layout (location = 2) in vec2 center;
layout (location = 3) in vec2 size;
layout (location = 4) in vec3 color;
layout (location = 5) in float rotation;

uniform mat3 projection;
uniform float cam_zoom;
uniform vec2 cam_pos;

out vec3 v_color;
out vec2 v_local;

void main()
{
    float rotation_cos = cos(rotation);
    float rotation_sin = sin(rotation);
    mat2 rot_mat = mat2(
        rotation_cos,  rotation_sin,
        -rotation_sin, rotation_cos
    );
    vec2 local = rot_mat * (vertex * size);
    vec2 world = local + center;
    vec2 camera = (world - cam_pos) * cam_zoom;

    vec3 clip = projection * vec3(camera, 1.0);

    gl_Position = vec4(clip.xy, float(instance_depth), 1.0);

    v_color = color;
    v_local = vertex;
}

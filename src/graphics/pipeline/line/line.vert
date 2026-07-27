#version 330 core

layout(location = 0) in vec2 vertex;

layout(location = 1) in int instance_depth;
layout(location = 2) in vec2 start;
layout(location = 3) in vec2 end;
layout(location = 4) in float width;
layout(location = 5) in vec3 color;

uniform mat3 projection;
uniform float cam_zoom;
uniform vec2 cam_pos;

out vec3 v_color;

void main()
{
    vec2 center = (start + end) * 0.5;

    vec2 dir = end - start;
    float length = length(dir);

    dir = normalize(dir);

    vec2 normal = vec2(-dir.y, dir.x);

    vec2 local =
        dir    * (vertex.x * length) +
        normal * (vertex.y * width);

    vec2 world = center + local;

    vec2 camera = (world - cam_pos) * cam_zoom;

    vec3 clip = projection * vec3(camera, 1.0);

    gl_Position = vec4(clip.xy, float(instance_depth), 1.0);

    v_color = color;
}
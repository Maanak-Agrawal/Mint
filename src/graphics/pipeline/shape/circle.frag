#version 330 core

in vec2 v_local;
in vec3 v_color;
out vec4 FragColor;

void main()
{
    float dist = length(v_local);

    if (dist > 0.5)
    {
        discard;
    }
    dist *= 0.5;
    FragColor = vec4(vec3(abs(sin(dist * 2.0f)) / 5).xy, tan(100 / sin( 100 * cos(sin(1 / dist)))) * 0.1, 1.0);
}

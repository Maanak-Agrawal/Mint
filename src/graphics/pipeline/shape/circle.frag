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
    FragColor = vec4(v_color, 1.0);
}

#version 330 core
layout(location = 0) in vec2 position;

uniform mat4 transform;
out vec2 uv;

void main()
{
    uv = position + vec2(0.5);
    gl_Position = transform * vec4(position, 0.0, 1.0);
}

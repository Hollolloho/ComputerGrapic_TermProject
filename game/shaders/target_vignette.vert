#version 330 core
layout(location = 0) in vec2 position;

uniform mat4 transform;
out vec2 screen; // -1~1 화면 좌표

void main()
{
    screen = position;
    gl_Position = transform * vec4(position, 0.0, 1.0);
}

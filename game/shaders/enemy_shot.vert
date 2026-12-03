#version 330 core
layout(location = 0) in vec2 position;

uniform mat4 transform;
out vec2 ringPosition;

void main()
{
    // -1~1 사각형 좌표를 그대로 넘겨 프래그먼트에서 중심까지의 거리를 잰다.
    ringPosition = position;
    gl_Position = transform * vec4(position, 0.0, 1.0);
}

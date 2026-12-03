#version 330 core
layout(location = 0) in vec2 position;

uniform mat4 transform;
uniform vec4 frame; // xy: 시트 칸의 왼쪽 아래 UV, zw: 칸 크기
out vec2 uv;

void main()
{
    // -1~1 사각형을 0~1로 바꾼 뒤 시트의 한 칸으로 옮긴다.
    uv = frame.xy + (position * 0.5 + vec2(0.5)) * frame.zw;
    gl_Position = transform * vec4(position, 0.0, 1.0);
}

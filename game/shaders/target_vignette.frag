#version 330 core
in vec2 screen;
out vec4 fragColor;

uniform vec4 color; // rgb: 연한 붉은색, a: 가장자리 불투명도
uniform float aspect; // 가로/세로
uniform vec2 edge; // x: 물들기 시작하는 거리 비율, y: 가장 짙어지는 거리 비율

// 포탑 조준 경고. 화면 가운데는 투명하고 가장자리로 갈수록 붉게 물든다.
void main()
{
    // 가로가 긴 화면에서도 둥글게 퍼지도록 가로를 늘리고, 모서리까지 거리를 1로 맞춘다.
    vec2 p = vec2(screen.x * aspect, screen.y);
    float distanceRatio = length(p) / length(vec2(aspect, 1.0));
    float tint = smoothstep(edge.x, edge.y, distanceRatio);
    fragColor = vec4(color.rgb, color.a * tint * tint);
}

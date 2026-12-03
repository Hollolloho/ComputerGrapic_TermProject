#version 330 core
in vec2 ringPosition;
out vec4 fragColor;

uniform vec3 ringColor;
uniform float fade;
uniform vec2 band;  // x: 띠 중심 반지름, y: 띠 폭
uniform vec3 hot;   // x: 달아오른 가장자리 반지름, y: 폭, z: 섞는 정도

void main()
{
    // 반지름 1 근처에만 얇은 띠를 남긴다. 안쪽 가장자리는 하얗게 달아오른 색이다.
    float r = length(ringPosition);
    float ring = 1.0 - smoothstep(0.0, band.y, abs(r - band.x));
    float innerHot = 1.0 - smoothstep(0.0, hot.y, abs(r - hot.x));
    if (ring <= 0.0)
        discard;
    vec3 color = mix(ringColor, vec3(1.0, 0.96, 0.93), innerHot * hot.z);
    fragColor = vec4(color, ring * fade);
}

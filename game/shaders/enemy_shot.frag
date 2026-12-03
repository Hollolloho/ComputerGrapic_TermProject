#version 330 core
in vec2 ringPosition;
out vec4 fragColor;

uniform vec3 ringColor;
uniform float fade;

void main()
{
    // 반지름 1 근처에만 얇은 띠를 남긴다. 안쪽 가장자리는 하얗게 달아오른 색이다.
    float r = length(ringPosition);
    float band = 1.0 - smoothstep(0.0, 0.14, abs(r - 0.84));
    float innerHot = 1.0 - smoothstep(0.0, 0.06, abs(r - 0.77));
    if (band <= 0.0)
        discard;
    vec3 color = mix(ringColor, vec3(1.0, 0.96, 0.93), innerHot * 0.85);
    fragColor = vec4(color, band * fade);
}

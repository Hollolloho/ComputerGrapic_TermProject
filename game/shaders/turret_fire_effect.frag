#version 330 core
in vec2 uv;
out vec4 fragColor;

uniform sampler2D spriteTexture;
uniform vec4 color;
uniform int procedural; // 0: 화염 텍스처, 1: 부드러운 타원(불꽃·총구 빛), 2: 가는 빛줄기(조준 레이저)

// 포탑 총구 화염·불꽃·조준 레이저. 가산 합성으로 그린다.
void main()
{
    if (procedural == 1)
    {
        float edge = length(uv * 2.0 - 1.0);
        float glow = 1.0 - smoothstep(0.0, 1.0, edge);
        vec3 hot = mix(color.rgb, vec3(1.0), 1.0 - smoothstep(0.0, 0.35, edge));
        fragColor = vec4(hot, color.a * glow * glow);
        return;
    }
    if (procedural == 2)
    {
        // 폭 방향으로만 부드럽게 사라지고, 가운데 심은 희게 달아오른다. 두 끝은 살짝 흐려진다.
        float across = abs(uv.y * 2.0 - 1.0);
        float glow = 1.0 - smoothstep(0.0, 1.0, across);
        float ends = smoothstep(0.0, 0.04, uv.x) * smoothstep(1.0, 0.9, uv.x);
        vec3 hot = mix(color.rgb, vec3(1.0), 1.0 - smoothstep(0.0, 0.3, across));
        fragColor = vec4(hot, color.a * glow * glow * ends);
        return;
    }
    vec4 sprite = texture(spriteTexture, uv);
    fragColor = vec4(color.rgb * sprite.rgb, color.a * sprite.a);
}

#version 330 core
in vec2 uv;
out vec4 fragColor;

uniform sampler2D spriteTexture;
uniform vec4 color;
uniform bool procedural;

// 포탑 총구 화염·불꽃. 가산 합성으로 그린다.
// 화염은 텍스처를, 불꽃은 가운데가 뜨거운 부드러운 타원을 쓴다.
void main()
{
    if (procedural)
    {
        float edge = length(uv * 2.0 - 1.0);
        float glow = 1.0 - smoothstep(0.0, 1.0, edge);
        vec3 hot = mix(color.rgb, vec3(1.0), 1.0 - smoothstep(0.0, 0.35, edge));
        fragColor = vec4(hot, color.a * glow * glow);
        return;
    }
    vec4 sprite = texture(spriteTexture, uv);
    fragColor = vec4(color.rgb * sprite.rgb, color.a * sprite.a);
}
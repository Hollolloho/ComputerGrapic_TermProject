#version 330 core
in vec2 uv;
out vec4 fragColor;

uniform sampler2D spriteTexture;
uniform vec4 color;
uniform float hotMix;
uniform float maskGain; // 회색 텍스처를 밝게 끌어올리는 배율

// 보스 발사 전자기장·번개. 가산 합성으로 그린다.
// 검은 바탕의 Kenney 텍스처와 투명 바탕의 번개 시트를 모두 쓰도록 밝기와 알파를 곱해 모양을 얻는다.
void main()
{
    vec4 sprite = texture(spriteTexture, uv);
    float mask = min(sprite.a * max(sprite.r, max(sprite.g, sprite.b)) * maskGain, 1.0);
    if (mask <= 0.0)
        discard;
    vec3 tint = mix(color.rgb, vec3(1.0), mask * mask * hotMix);
    fragColor = vec4(tint, color.a * mask);
}

#version 330 core
in vec2 uv;
out vec4 fragColor;

uniform sampler2D spriteTexture;
uniform vec4 color;
uniform float hotMix;
uniform float maskGain; // 회색 텍스처를 밝게 끌어올리는 배율
uniform int mode; // 0: 텍스처 스프라이트, 1: 바닥 파동 앞부분의 전기 선
// mode 1에서 사각형 반지름 기준 비율. x: 앞부분 반지름, y: 선 두께, z: 꺾임 폭, w: 뒤에 남는 빛 길이
uniform vec4 wave;
// mode 1. x: 한 바퀴 꺾임 수, y: 꺾임 모양 번호(시간에 따라 바뀜), z: 뒤에 남는 빛 밝기, w: 방전 줄기 밝기
uniform vec4 waveShape;

const float TwoPi = 6.2831853;

float Hash(float n)
{
    return fract(sin(n) * 43758.5453);
}

// 한 바퀴(count칸)를 이어 붙인 1차원 값 노이즈. 0과 count가 같은 값이라 이음매가 없다.
// 칸 사이를 직선으로 이어 번개처럼 각지게 꺾인다.
float RingNoise(float x, float count, float seed)
{
    float i = floor(x);
    float a = Hash(mod(i, count) + seed * 17.0);
    float b = Hash(mod(i + 1.0, count) + seed * 17.0);
    return mix(a, b, fract(x));
}

// 파동 앞부분: 들쭉날쭉한 밝은 전기 선, 그 뒤로 남는 빛과 가는 방전 줄기.
float WaveMask()
{
    vec2 p = uv * 2.0 - 1.0;
    float r = length(p);
    float around = (atan(p.y, p.x) / TwoPi + 0.5) * waveShape.x;
    float seed = waveShape.y;
    // 큰 꺾임과 잔 꺾임을 섞어 번개처럼 각지게 한다.
    float jag = RingNoise(around, waveShape.x, seed) * 0.65 +
                RingNoise(around * 3.0, waveShape.x * 3.0, seed + 5.0) * 0.35;
    float front = wave.x + (jag - 0.5) * 2.0 * wave.z;
    float d = r - front;
    float line = exp(-abs(d) / max(wave.y, 1e-4));
    // 뒤에 남는 빛은 wave.w 길이로 사라지고, 방전 줄기는 그 1/3 길이 안에서만 보인다.
    float behind = step(d, 0.0) * exp(d / max(wave.w, 1e-4));
    float near = step(d, 0.0) * exp(3.0 * d / max(wave.w, 1e-4));
    float streak = pow(RingNoise(around * 5.0, waveShape.x * 5.0, seed + 11.0), 8.0);
    return line + behind * waveShape.z + near * streak * waveShape.w;
}

// 보스 발사 전자기장·번개. 가산 합성으로 그린다.
// 검은 바탕의 Kenney 텍스처와 투명 바탕의 번개 시트를 모두 쓰도록 밝기와 알파를 곱해 모양을 얻는다.
void main()
{
    float mask;
    if (mode == 1)
    {
        mask = min(WaveMask() * maskGain, 1.0);
    }
    else
    {
        vec4 sprite = texture(spriteTexture, uv);
        mask = min(sprite.a * max(sprite.r, max(sprite.g, sprite.b)) * maskGain, 1.0);
    }
    if (mask <= 0.0)
        discard;
    vec3 tint = mix(color.rgb, vec3(1.0), mask * mask * hotMix);
    fragColor = vec4(tint, color.a * mask);
}

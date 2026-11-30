#version 330 core

in vec3 worldPosition;
in vec3 worldNormal;
in vec2 doorUv;
uniform vec3 tint;
uniform vec3 emission;
uniform int material;
uniform vec3 eyePosition;
uniform sampler2D doorTexture;
uniform sampler2D surfaceTexture;
uniform sampler2D concreteTexture;
uniform sampler2D vaporAtlas;
uniform float time;
uniform int mode;
uniform bool gateOpen;
out vec4 color;

vec3 Light(vec3 point, vec3 intensity, vec3 normal)
{
    vec3 direction = point - worldPosition;
    float dist2 = dot(direction, direction);
    float falloff = 1.0 / (0.42 + dist2);
    float diffuse = max(dot(normal, normalize(direction)), 0.0);
    vec3 view = normalize(eyePosition - worldPosition);
    float gloss = pow(max(dot(normalize(normalize(direction) + view), normal), 0.0), 38.0);
    return intensity * falloff * (0.16 + 0.84 * diffuse + 0.20 * gloss);
}

// 아틀라스 한 장에서 인접한 프레임을 섞어 낮은 속도로 이어지는 안개를 그린다.
float VaporFrame(float frame)
{
    float tile = mod(frame, 8.0);
    vec2 cell = vec2(mod(tile, 4.0), 1.0 - floor(tile / 4.0));
    vec2 point = mix(vec2(0.035), vec2(0.965), doorUv);
    return texture(vaporAtlas, (cell + point) / vec2(4, 2)).r;
}

vec3 Surface(vec3 normal)
{
    vec2 uv = worldPosition.xz / 2.65;
    if (abs(normal.y) < 0.65)
    {
        float span = abs(normal.x) > abs(normal.z) ? worldPosition.z : worldPosition.x;
        uv = vec2(span / 2.60, worldPosition.y / 2.35);
    }
    if (material == 1)
        return clamp(texture(concreteTexture, uv).rgb * 3.0 + 0.41, 0.32, 1.48);
    vec3 steel = texture(surfaceTexture, uv).rgb;
    return mix(vec3(1.0), clamp(steel * 4.8 + 0.22, 0.3, 1.48), smoothstep(0.04, 0.27, tint.r));
}

vec3 FloorGlint()
{
    vec3 ray = reflect(normalize(worldPosition - eyePosition), vec3(0, 1, 0));
    vec3 reflection = worldPosition + ray * (4.14 / max(ray.y, 0.01));
    float beam = 1.0 - smoothstep(0.68, 1.26, abs(reflection.x));
    float span = min(abs(reflection.z - 2.48), min(abs(reflection.z - 5.02), abs(reflection.z - 7.64)));
    return vec3(0.29, 0.47, 0.53) * beam * (1.0 - smoothstep(0.025, 0.46, span)) * 0.07;
}

void main()
{
    if (mode >= 3)
    {
        float play = time * 2.0 + (mode == 4 ? 2.7 : 0.0);
        float alpha = mix(VaporFrame(floor(play)), VaporFrame(floor(play) + 1.0), fract(play));
        float bounds = smoothstep(0.0, 0.11, doorUv.x) * (1.0 - smoothstep(0.89, 1.0, doorUv.x))
                     * smoothstep(0.0, 0.11, doorUv.y) * (1.0 - smoothstep(0.80, 1.0, doorUv.y));
        vec3 haze = mode == 3 ? vec3(0.27, 0.49, 0.55) : vec3(0.63, 0.36, 0.25);
        color = vec4(haze, alpha * bounds * (gateOpen ? 0.76 : 0.58));
        return;
    }

    vec3 normal = normalize(worldNormal);
    // 정비등은 낮아진 전력으로 켜 두고, 문 주변 경고등은 느리게 밝아졌다 어두워진다.
    float pulse = 0.76 + 0.24 * cos(time * 2.094395);
    vec3 signal = gateOpen ? vec3(0.11, 0.52, 0.47) : vec3(0.94, 0.16, 0.041) * pulse;
    vec3 light = vec3(0.018, 0.024, 0.032);
    vec3 worklight = vec3(0.45, 0.68, 0.76);
    light += Light(vec3(0.0, 4.06, 2.48), worklight * 1.90, normal);
    light += Light(vec3(0.0, 4.06, 5.02), worklight * 1.28, normal);
    light += Light(vec3(0.0, 4.06, 7.64), worklight * 0.90, normal);
    light += Light(vec3(1.63, 2.58, 0.96), signal * 2.20, normal);
    light += Light(vec3(-1.48, 2.18, 1.73), vec3(0.13, 0.45, 0.53) * 1.45, normal);
    light += Light(vec3(2.52, 0.45, 5.44), vec3(0.07, 0.33, 0.42) * 1.16, normal);

    vec3 linear;
    if (mode == 0)
    {
        linear = tint * 0.93 * Surface(normal) * light + emission * 0.43;
        if (material == 2)
            linear += signal * 0.78;
        if (normal.y > 0.96 && abs(worldPosition.y) < 0.002 && abs(worldPosition.x) < 1.79)
            linear += FloorGlint();
    }
    else
    {
        linear = texture(doorTexture, doorUv).rgb * 1.95 * light;
    }
    // 앞쪽은 선명하게 두고 먼 설비에만 약하게 찬 공기색을 섞는다.
    float depth = smoothstep(2.3, 11.0, distance(eyePosition, worldPosition));
    linear = mix(linear, vec3(0.012, 0.020, 0.025), depth * 0.26);
    vec3 srgb = pow(linear / (1.0 + linear), vec3(1.0 / 2.2));
    color = vec4(srgb, 1);
}

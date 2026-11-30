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
uniform float time;
uniform int mode;
uniform float gateProgress;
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

// 6초 주기를 쓰고, 문 쪽으로 갈수록 정비등이 늦게 약해진다.
float WorkPower(float delay)
{
    float phase = mod(time - delay + 6.0, 6.0);
    float dip = smoothstep(1.05, 1.65, phase) * (1.0 - smoothstep(3.85, 5.18, phase));
    return mix(0.70, 0.04, dip);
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
    vec3 normal = normalize(worldNormal);
    // 후방의 타이틀 시점에서는 정비등의 전원을 끈다. 문에 가까워지는 동안 부드럽게 켠다.
    float servicePower = 1.0 - smoothstep(3.75, 6.58, eyePosition.z);
    float pulse = 1.0 + 0.22 * cos(time * 1.570796);
    float latePulse = 1.0 + 0.26 * cos(time * 1.570796 - 1.12);
    vec3 signal = vec3(0.89, 0.056, 0.026) * (0.93 + 0.36 * gateProgress) * pulse;
    vec3 light = vec3(0.009, 0.013, 0.018);
    vec3 worklight = vec3(0.39, 0.61, 0.70);
    light += Light(vec3(0.0, 4.06, 2.48), worklight * (2.10 * servicePower * WorkPower(1.10)), normal);
    light += Light(vec3(0.0, 4.06, 5.02), worklight * (1.34 * servicePower * WorkPower(0.55)), normal);
    light += Light(vec3(0.0, 4.06, 7.64), worklight * (1.10 * servicePower * WorkPower(0.0)), normal);
    light += Light(vec3(1.63, 2.58, 0.96), signal * 2.55, normal);
    light += Light(vec3(-1.68, 2.06, 1.82), signal * 0.92, normal);
    light += Light(vec3(2.60, 2.10, 4.34), vec3(1.0, 0.069, 0.031) * (1.25 * latePulse), normal);
    light += Light(vec3(-2.53, 0.49, 6.25), vec3(0.048, 0.27, 0.38) * 0.85, normal);

    vec3 linear;
    if (mode == 0)
    {
        float delay = worldPosition.z < 3.7 ? 1.10 : worldPosition.z < 6.4 ? 0.55 : 0.0;
        float lampPower = material == 3 ? servicePower * WorkPower(delay) : 0.41;
        linear = tint * 0.93 * Surface(normal) * light + emission * lampPower;
        if (material == 2)
            linear += signal * 0.75;
        if (normal.y > 0.96 && abs(worldPosition.y) < 0.002 && abs(worldPosition.x) < 1.79)
            linear += FloorGlint() * (servicePower * WorkPower(delay));
    }
    else
    {
        linear = texture(doorTexture, doorUv).rgb * 2.00 * light;
    }
    float depth = smoothstep(2.3, 11.0, distance(eyePosition, worldPosition));
    linear = mix(linear, vec3(0.028, 0.008, 0.011), depth * 0.22);
    vec3 srgb = pow(linear / (1.0 + linear), vec3(1.0 / 2.2));
    color = vec4(srgb, 1);
}

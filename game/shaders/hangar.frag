#version 330 core

in vec3 worldPosition;
in vec3 worldNormal;
in vec2 doorUv;
uniform vec3 tint;
uniform vec3 eyePosition;
uniform sampler2D doorTexture;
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

void main()
{
    vec3 normal = normalize(worldNormal);
    vec3 status = gateOpen ? vec3(0.11, 0.79, 0.66) : vec3(1.0, 0.19, 0.08);
    vec3 light = vec3(0.035, 0.049, 0.063);
    light += Light(vec3(-1.55, 3.26, 1.23), vec3(0.18, 0.85, 1.02) * 2.0, normal);
    light += Light(vec3(-1.55, 3.26, 3.11), vec3(0.17, 0.77, 1.08) * 1.5, normal);
    light += Light(vec3( 1.57, 3.02, 0.56), status * 1.1, normal);
    light += Light(vec3( 0.23, 2.27, 3.67), vec3(0.58, 0.65, 0.75) * 0.78, normal);

    vec3 metal = mode == 0 ? tint * tint * 0.58 : texture(doorTexture, doorUv).rgb * 1.9;
    vec3 linear = metal * light;
    if (mode == 0)
    {
        // 기존 천장 조명 메시를 형상 그대로 발광시킨다.
        float fixture = step(3.45, worldPosition.y) * (1.0 - step(3.49, worldPosition.y))
                      * (1.0 - step(0.061, abs(abs(worldPosition.x) - 1.555)));
        float rightSide = step(0.0, worldPosition.x);
        linear += fixture * mix(vec3(0.12, 0.82, 1.04), status, rightSide) * 1.36;
        float lane = (1.0 - smoothstep(0.012, 0.030, abs(abs(worldPosition.x) - 1.04)));
        float part = smoothstep(0.09, 0.15, fract(worldPosition.z / 1.08)) *
                     (1.0 - smoothstep(0.82, 0.90, fract(worldPosition.z / 1.08)));
        float floor = (1.0 - step(0.003, abs(worldPosition.y))) * step(0.25, worldPosition.z);
        linear += floor * lane * part * vec3(0.06, 0.36, 0.45);
    }
    vec3 srgb = pow(linear / (1.0 + linear), vec3(1.0 / 2.2));
    color = vec4(srgb, 1);
}

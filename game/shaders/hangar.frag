#version 330 core

in vec3 worldPosition;
in vec3 worldNormal;
in vec2 doorUv;
uniform vec3 tint;
uniform vec3 eyePosition;
uniform sampler2D doorTexture;
uniform sampler2D surfaceTexture;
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

vec3 SteelSurface(vec3 normal)
{
    vec2 uv = worldPosition.xz / 2.15;
    if (abs(normal.y) < 0.65)
    {
        float span = abs(normal.x) > abs(normal.z) ? worldPosition.z : worldPosition.x;
        uv = vec2(span / 2.08, worldPosition.y / 2.38);
    }
    vec3 steel = texture(surfaceTexture, uv).rgb;
    float flatPanel = smoothstep(0.22, 0.54, tint.r);
    return mix(vec3(1.0), clamp(steel * 4.8 + 0.22, 0.25, 1.60), flatPanel * 0.93);
}

vec3 FloorGlint()
{
    // 바닥에 반사되는 띠가 같은 3D 조명 위치와 카메라 시선을 따른다.
    vec3 ray = reflect(normalize(worldPosition - eyePosition), vec3(0, 1, 0));
    vec3 reflection = worldPosition + ray * (3.46 / max(ray.y, 0.01));
    float bar = 1.0 - smoothstep(0.04, 0.24, abs(abs(reflection.x) - 1.555));
    float range = smoothstep(0.48, 0.90, reflection.z) * (1.0 - smoothstep(4.8, 5.28, reflection.z));
    float segment = smoothstep(0.10, 0.19, fract((reflection.z - 0.25) / 1.77));
    vec3 tint = reflection.x < 0.0 ? vec3(0.065, 0.36, 0.45) : vec3(0.26, 0.060, 0.026);
    return tint * bar * range * segment * 0.22;
}

void main()
{
    if (mode >= 3)
    {
        float play = time * 2.0 + (mode == 4 ? 2.7 : 0.0);
        float alpha = mix(VaporFrame(floor(play)), VaporFrame(floor(play) + 1.0), fract(play));
        float bounds = smoothstep(0.0, 0.11, doorUv.x) * (1.0 - smoothstep(0.89, 1.0, doorUv.x))
                     * smoothstep(0.0, 0.11, doorUv.y) * (1.0 - smoothstep(0.80, 1.0, doorUv.y));
        vec3 haze = mode == 3 ? vec3(0.35, 0.64, 0.74) : vec3(0.65, 0.43, 0.36);
        color = vec4(haze, alpha * bounds * (gateOpen ? 0.68 : 0.49));
        return;
    }

    vec3 normal = normalize(worldNormal);
    float pulse = 0.78 + 0.22 * cos(time * 2.094395);
    vec3 status = gateOpen ? vec3(0.11, 0.79, 0.66) : vec3(1.0, 0.19, 0.08) * pulse;
    vec3 light = vec3(0.035, 0.049, 0.063);
    light += Light(vec3(-1.55, 3.26, 1.23), vec3(0.18, 0.85, 1.02) * 2.0, normal);
    light += Light(vec3(-1.55, 3.26, 3.11), vec3(0.17, 0.77, 1.08) * 1.5, normal);
    light += Light(vec3( 1.57, 3.02, 0.56), status * 1.1, normal);
    light += Light(vec3( 0.23, 2.27, 3.67), vec3(0.58, 0.65, 0.75) * 0.78, normal);

    vec3 metal = mode == 0 ? tint * tint * 0.64 * SteelSurface(normal) : texture(doorTexture, doorUv).rgb * 1.9;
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
        if (floor > 0.0)
        {
            vec2 underDrone = (worldPosition.xz - vec2(-1.78, 1.13)) / vec2(0.88, 0.47);
            float contact = exp(-2.6 * dot(underDrone, underDrone));
            linear = linear * (1.0 - 0.44 * contact) + FloorGlint();
        }
    }
    vec3 srgb = pow(linear / (1.0 + linear), vec3(1.0 / 2.2));
    color = vec4(srgb, 1);
}

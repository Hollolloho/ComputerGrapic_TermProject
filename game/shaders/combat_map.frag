#version 330 core

in vec3 worldPos;
in vec3 mapNormal;

uniform vec3 baseColor;
uniform vec3 emissionColor;
uniform vec3 specularColor;
uniform float shininess;
uniform vec3 doorLightPos;
uniform vec3 emergencyLightPos[32];
uniform int emergencyLightCount;
uniform vec3 eyePos;
uniform sampler2D facadeTexture;
uniform bool hasFacadeTexture;

out vec4 fragColor;

vec3 PointLight(vec3 N, vec3 lightPos, vec3 lightColor, float radius)
{
    vec3 toLight = lightPos - worldPos;
    float distanceSquared = dot(toLight, toLight);
    if (distanceSquared >= radius * radius)
        return vec3(0.0);

    float d = sqrt(distanceSquared);
    vec3 L = toLight / max(d, 0.001);
    float diffuse = max(dot(N, L), 0.0);
    if (diffuse <= 0.0)
        return vec3(0.0);

    vec3 V = normalize(eyePos - worldPos);
    float specular = pow(max(dot(reflect(-L, N), V), 0.0), max(shininess, 1.0));
    float attenuation = 1.0 / (1.0 + 0.20 * d + 0.14 * d * d);
    attenuation *= 1.0 - smoothstep(radius - 2.0, radius, d);
    return (baseColor * diffuse + 0.12 * specularColor * specular) * lightColor * attenuation;
}

// 멀수록 배경색으로 섞어 공간의 깊이를 만든다. 6m부터 22m까지 최대 85%.
vec3 ApplyFog(vec3 displayColor)
{
    float distanceToEye = length(worldPos - eyePos);
    float fog = 0.85 * smoothstep(6.0, 22.0, distanceToEye);
    return mix(displayColor, vec3(0.025, 0.04, 0.065), fog);
}

void main()
{
    vec3 N = normalize(mapNormal);
    // 격납고에 면한 문틀에만 청록색 정비등과 주황색 경고등을 비춘다.
    if (eyePos.z > 0.0 && N.z > 0.5 && worldPos.z >= -0.014 &&
        worldPos.z < 0.16 && abs(worldPos.x) < 3.11 && worldPos.y < 3.40)
    {
        vec3 teal = PointLight(N, vec3(-1.72, 3.1, 0.83), vec3(0.2, 0.90, 1.1), 4.6);
        vec3 alert = PointLight(N, vec3(1.7, 2.85, 0.65), vec3(1.7, 0.28, 0.11), 3.9);
        float side = step(1.77, abs(worldPos.x));
        float angle = abs(worldPos.x) * 1.6 - worldPos.y;
        float groove = 1.0 - smoothstep(0.0, 0.035, abs(fract(angle + 0.5) - 0.5));
        vec3 metal = baseColor * vec3(0.22, 0.29, 0.37) * (1.0 - 0.38 * groove * side);
        vec3 lighting = metal + 0.74 * teal + 0.80 * alert;
        if (hasFacadeTexture)
        {
            vec3 steel = texture(facadeTexture, worldPos.xy / vec2(2.23, 2.6)).rgb;
            lighting *= 0.64 * mix(vec3(1.0), clamp(steel * 4.8 + 0.25, 0.35, 1.85), side * 0.91);
        }
        vec3 facade = clamp(lighting + emissionColor, 0.0, 1.0);
        fragColor = vec4(ApplyFog(pow(facade, vec3(1.0 / 2.2))), 1.0);
        return;
    }
    vec3 lightDirection = normalize(vec3(-0.35, 0.9, 0.4));
    // 그늘진 면을 어둡게 낮춰 붉은 비상등이 더 돋보이게 한다.
    float light = 0.25 + 0.55 * max(dot(N, lightDirection), 0.0);
    vec3 doorLight = PointLight(N, doorLightPos, vec3(0.65, 0.80, 0.87), 5.5);
    vec3 emergencyLight = vec3(0.0);
    for (int i = 0; i < emergencyLightCount; ++i)
        emergencyLight += PointLight(N, emergencyLightPos[i], vec3(1.65, 0.045, 0.025), 5.5);
    vec3 diffuse = baseColor * light;
    if (hasFacadeTexture && abs(N.x) > 0.5 && abs(worldPos.x) > 2.98 &&
        worldPos.z > -6.5 && worldPos.z < 0.0)
    {
        // 문 안쪽의 재질을 짧게 이어 붙여 격납고와 첫 복도를 한 공간처럼 연결한다.
        float weight = 0.73 * smoothstep(-6.5, -2.2, worldPos.z);
        vec3 steel = texture(facadeTexture, vec2(-worldPos.z, worldPos.y) / vec2(2.08, 2.38)).rgb;
        diffuse *= mix(vec3(1.0), clamp(steel * 4.5 + 0.25, 0.32, 1.7), weight);
    }
    if (hasFacadeTexture && worldPos.z < 0.0)
    {
        // 격리 통로의 낮은 조도를 문 안쪽에서 서서히 풀어준다.
        float entrance = smoothstep(-8.0, -0.6, worldPos.z);
        diffuse *= mix(vec3(1.0), vec3(0.59, 0.65, 0.70), entrance);
    }
    vec3 color = clamp(diffuse + emissionColor + doorLight + emergencyLight, 0.0, 1.0);
    fragColor = vec4(ApplyFog(pow(color, vec3(1.0 / 2.2))), 1.0);
}

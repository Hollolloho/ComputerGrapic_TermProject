#version 330 core

in vec2 uv;
uniform sampler2D titleImage;
uniform sampler2D wordmarkMask;
uniform float titleTime;
uniform float introTime;
uniform float menuOpacity;
uniform float wordmarkOpacity;
uniform vec4 buttonBoxes[4];
uniform float buttonGlow[4];
uniform int pressedButton;
uniform float pressProgress;
out vec4 color;

const vec3 Red = vec3(1.0, 0.19, 0.18);
const vec2 Lens = vec2(0.3564, 0.360);
const vec2 WallLamp = vec2(0.119, 0.126);
const vec2 Aspect = vec2(1672.0 / 941.0, 1.0);
const float AlarmTurnSeconds = 4.5;

float AlarmBeam(vec2 offset, vec2 direction)
{
    float along = dot(offset, direction);
    float across = length(offset - direction * along);
    // 반사판이 모은 밝은 중심과 렌즈 밖으로 새는 약한 빛을 겹친다.
    float beamWidth = 0.010 + 0.13 * max(0.0, along);
    float core = 1.0 - smoothstep(beamWidth * 0.30, beamWidth, across);
    float fringe = 1.0 - smoothstep(beamWidth * 0.60, beamWidth * 2.7, across);
    float reach = smoothstep(0.014, 0.036, along) * (1.0 - smoothstep(0.11, 0.32, along));
    return (0.75 * core + 0.25 * fringe) * reach;
}

float AlarmReflection(vec2 point)
{
    // 타이틀 이미지에서 왼쪽 벽과 문틀에 반사가 더 많이 남는다.
    float wall = 1.0 - smoothstep(0.146, 0.174, point.x);
    float frame = 1.0 - smoothstep(0.003, 0.024, abs(point.x - 0.147));
    float lintelHeight = 0.030 + 0.37 * (point.x - 0.15);
    float lintel = (1.0 - smoothstep(0.004, 0.025, abs(point.y - lintelHeight)))
                 * smoothstep(0.14, 0.17, point.x);
    return mix(0.28, 0.82, wall) + 0.24 * frame + 0.36 * lintel;
}

vec3 WallAlarm(vec2 point, vec3 background)
{
    vec2 offset = (point - WallLamp) * Aspect;
    if (dot(offset, offset) > 0.38 * 0.38) return background;

    // 반사판이 돌 때 렌즈 안의 밝은 부분과 벽에 닿는 빛의 각도가 함께 이동한다.
    float rotation = titleTime * (radians(360.0) / AlarmTurnSeconds) - 1.4;
    // 화면에서 아래쪽이 +Y이므로 각도가 증가할 때 빛이 시계 방향으로 한 바퀴 돈다.
    vec2 direction = vec2(cos(rotation), sin(rotation));
    float flash = pow(max(0.0, direction.x), 14.0);
    float wash = (0.24 + 0.11 * flash) * AlarmBeam(offset, direction);

    // 이미지에 그려진 렌즈의 기울기에 맞춰 내부의 밝은 띠만 지나가게 한다.
    vec2 lensPoint = vec2(offset.x, offset.y - 0.32 * offset.x) / vec2(0.024, 0.039);
    float glass = 1.0 - smoothstep(0.82, 1.0, max(abs(lensPoint.x), abs(lensPoint.y)));
    float stripe = 1.0 - smoothstep(0.06, 0.36, abs(lensPoint.x - 0.66 * direction.y));
    float halo = 1.0 - smoothstep(0.02, 1.0, length(offset / vec2(0.092, 0.085)));
    float lensDetail = mix(0.62, 1.0, smoothstep(0.12, 0.62, background.g));
    vec3 hotspot = vec3(0.26, 0.17, 0.065) * glass * stripe * lensDetail * flash;
    background *= 1.0 - (1.0 - flash) * (0.32 * glass + 0.12 * halo);

    float reflection = wash * AlarmReflection(point);
    return background + Red * (0.075 * flash * halo + reflection) + hotspot;
}

vec3 ShowWordmark(vec3 background)
{
    const vec4 box = vec4(0.642, 0.365, 0.284, 0.075);
    vec2 point = (uv - box.xy) / box.zw;
    // PNG의 여백을 제외한 로고만 밝기 마스크로 읽는다.
    vec2 maskUv = vec2(0.060, 0.694) + point * vec2(0.879, -0.389);
    vec2 sampleX = dFdx(maskUv);
    vec2 sampleY = dFdy(maskUv);
    if (any(lessThan(point, vec2(0.0))) || any(greaterThan(point, vec2(1.0)))) return background;

    float ink = textureGrad(wordmarkMask, maskUv, sampleX, sampleY).r;
    ink = smoothstep(0.08, 0.96, ink);
    float reveal = smoothstep(0.15, 0.74, introTime);
    float edge = mix(-0.08, 1.13, reveal) - point.x;
    float visible = smoothstep(0.0, 0.13, edge);
    float glint = (1.0 - smoothstep(0.04, 0.19, edge)) * (1.0 - smoothstep(0.67, 0.85, introTime));
    vec3 inkColor = mix(vec3(0.92, 0.90, 0.85), vec3(1.0, 0.54, 0.41), glint);
    return mix(background, inkColor, ink * visible);
}

vec3 SurveillanceLight(vec2 point)
{
    vec2 fromLens = (point - Lens) * Aspect;
    float pulse = 0.58 + 0.42 * sin(titleTime * 1.8);
    float lensGlow = 1.0 - smoothstep(0.006, 0.048, length(fromLens));

    // 렌즈에서 복도 바닥으로 훑는 약한 빛과 바닥 반사.
    vec2 floorSpot = vec2(0.481 + 0.098 * sin(titleTime * 0.88),
                          0.757 + 0.019 * cos(titleTime * 0.88));
    vec2 ray = (floorSpot - Lens) * Aspect;
    float along = dot(fromLens, ray) / dot(ray, ray);
    float offset = length(fromLens - along * ray);
    float cone = 1.0 - smoothstep(0.004, 0.017 + 0.026 * clamp(along, 0.0, 1.0), offset);
    cone *= smoothstep(0.018, 0.16, along) * (1.0 - smoothstep(0.68, 1.0, along));
    float reflection = 1.0 - smoothstep(0.16, 1.0, length((point - floorSpot) / vec2(0.062, 0.019)));
    return Red * (lensGlow * (0.04 + 0.19 * pulse) + 0.073 * cone + 0.12 * reflection);
}

float MenuLight(vec4 box, float glow, bool pressed)
{
    vec2 point = (uv - box.xy) / box.zw;
    if (any(lessThan(point, vec2(0.0))) || any(greaterThan(point, vec2(1.0)))) return 0.0;

    float edge = smoothstep(0.06, 0.20, point.y) * (1.0 - smoothstep(0.83, 0.98, point.y));
    float glowFalloff = 1.0 - smoothstep(0.20, 0.50, abs(point.x - 0.5));
    float marker = 1.0 - smoothstep(0.012, 0.056, abs(point.y - 0.84));
    float light = glow * glowFalloff * (0.095 * edge + 0.76 * marker);
    if (pressed)
    {
        float sweep = 1.0 - smoothstep(0.015, 0.25, abs(point.x - mix(0.045, 0.98, pressProgress)));
        float softEnds = smoothstep(0.0, 0.08, point.x) * (1.0 - smoothstep(0.78, 1.0, point.x));
        light += edge * softEnds * (0.12 + 0.46 * sweep) * (1.0 - pressProgress);
    }
    return light;
}

void main()
{
    // 드론 부근만 조금 떠오르듯 이동시키고 벽과 메뉴 글자는 고정한다.
    float droneArea = length((uv - vec2(0.309, 0.327)) / vec2(0.178, 0.173));
    float influence = 1.0 - smoothstep(0.69, 1.46, droneArea);
    vec2 hover = vec2(0.0028 * sin(titleTime * 0.91), 0.0069 * sin(titleTime * 1.12));
    vec2 point = uv - influence * hover;
    vec3 background = texture(titleImage, vec2(point.x, 1.0 - point.y)).rgb;
    background *= mix(0.75, 1.0, smoothstep(0.0, 0.53, introTime));
    background = WallAlarm(uv, background);
    background += SurveillanceLight(point);

    for (int i = 0; i < 4; ++i)
        background += Red * menuOpacity * MenuLight(buttonBoxes[i], buttonGlow[i], i == pressedButton);
    color = vec4(mix(background, ShowWordmark(background), wordmarkOpacity), 1.0);
}

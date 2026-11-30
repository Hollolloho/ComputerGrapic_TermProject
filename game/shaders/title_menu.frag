#version 330 core

in vec2 uv;
uniform sampler2D wordmarkMask;
uniform float introTime;
uniform float menuOpacity;
uniform vec4 buttonBoxes[4];
uniform float buttonGlow[4];
uniform int pressedButton;
uniform float pressProgress;
out vec4 color;

float Wordmark()
{
    const vec4 box = vec4(0.662, 0.355, 0.245, 0.068);
    vec2 point = (uv - box.xy) / box.zw;
    vec2 maskUv = vec2(0.060, 0.694) + point * vec2(0.879, -0.389);
    float ink = smoothstep(0.08, 0.96, texture(wordmarkMask, maskUv).r);
    float reveal = mix(-0.08, 1.13, smoothstep(0.15, 0.74, introTime));
    float inside = step(0.0, point.x) * step(point.x, 1.0) *
                   step(0.0, point.y) * step(point.y, 1.0);
    return inside * ink * smoothstep(0.0, 0.13, reveal - point.x);
}

void main()
{
    const vec3 accent = vec3(0.48, 0.86, 0.83);
    float shade = 0.81 * smoothstep(0.38, 0.86, uv.x);
    vec3 ink = vec3(0.025, 0.041, 0.055) * shade;
    float alpha = shade;
    for (int i = 0; i < 4; ++i)
    {
        vec2 point = (uv - buttonBoxes[i].xy) / buttonBoxes[i].zw;
        if (any(lessThan(point, vec2(0.0))) || any(greaterThan(point, vec2(1.0))))
            continue;
        float choice = buttonGlow[i];
        float rule = 1.0 - smoothstep(0.009, 0.015, point.x);
        float sweep = i == pressedButton
            ? (1.0 - smoothstep(0.0, 0.27, abs(point.x - pressProgress))) * (1.0 - pressProgress)
            : 0.0;
        float light = menuOpacity * (0.14 * choice + 0.72 * rule * choice + 0.13 * sweep);
        ink = mix(ink, accent, light);
        alpha = mix(alpha, 1.0, light);
    }

    float mark = Wordmark();
    ink = mix(ink, vec3(0.92, 0.96, 0.96), mark);
    alpha = mix(alpha, 1.0, mark);
    color = vec4(ink / max(alpha, 0.001), alpha);
}

#version 330 core

in vec2 uv;
uniform sampler2D wordmarkMask;
uniform float introTime;
uniform float displayAspect;
out vec4 color;

float Wordmark()
{
    float scale = displayAspect / (16.0 / 9.0);
    float logoHeight = 0.061 * min(1.0, scale);
    vec4 box = vec4(0.0695, 0.377 - logoHeight, 0.213 / max(1.0, scale), logoHeight);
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
    float shade = 0.76 * (1.0 - smoothstep(0.19, 0.46, uv.x));
    float mark = Wordmark();
    float alpha = mix(shade, 1.0, mark);
    vec3 ink = mix(vec3(0.026, 0.019, 0.022) * shade, vec3(0.95, 0.92, 0.90), mark);
    color = vec4(ink / max(alpha, 0.001), alpha);
}

#version 330 core

in vec2 uv;
uniform sampler2D sceneFrame;
uniform float progress;
uniform bool useImage;
out vec4 color;

void main()
{
    bool arriving = progress >= 0.5;
    float look = arriving ? (1.0 - smoothstep(0.5, 0.84, progress))
                          : smoothstep(0.0, 0.5, progress);
    float shift = (arriving ? -0.04 : 0.055) * look;
    vec2 imageUv = vec2(mix(uv.x, 0.5, 2.0 * abs(shift)) + shift, 1.0 - uv.y);
    vec4 scene = useImage ? vec4(texture(sceneFrame, imageUv).rgb, 1.0) : vec4(0.0);

    // 옆으로 이동할 때 카메라 가까이 있는 문틀이 배경보다 빠르게 지나간다.
    float edge = mix(1.06, -1.20, smoothstep(0.18, 0.82, progress)) + 0.045 * (uv.y - 0.5);
    float panelX = uv.x - edge;
    float steel = smoothstep(0.0, 0.021, panelX) * (1.0 - smoothstep(1.105, 1.13, panelX));
    vec3 material = mix(vec3(0.044, 0.036, 0.039), vec3(0.074, 0.068, 0.072), steel);
    material += vec3(0.075, 0.023, 0.017) * (1.0 - smoothstep(0.0, 0.024, abs(panelX - 0.017)));
    bool occluded = panelX >= 0.0 && panelX <= 1.13;
    color = occluded ? vec4(material, 1.0) : scene;
}

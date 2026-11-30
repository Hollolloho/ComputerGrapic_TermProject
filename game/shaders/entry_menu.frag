#version 330 core

in vec2 uv;
uniform sampler2D bayImage;
out vec4 color;

void main()
{
    vec3 bay = texture(bayImage, vec2(uv.x, 1.0 - uv.y)).rgb;
    float menuShade = smoothstep(0.48, 0.72, uv.x) * 0.46;
    color = vec4(mix(bay, vec3(0.035, 0.027, 0.03), menuShade), 1.0);
}

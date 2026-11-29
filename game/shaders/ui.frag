#version 330 core

in vec2 uv;
uniform sampler2D ui;
uniform float opacity;
out vec4 color;

void main()
{
    color = texture(ui, uv);
    color.a *= opacity;
}

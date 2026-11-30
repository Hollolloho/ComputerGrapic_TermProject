#version 330 core

in vec3 position;
in vec3 normal;
uniform mat4 transform;
uniform mat4 model;
uniform int mode;
out vec3 worldPosition;
out vec3 worldNormal;
out vec2 doorUv;

void main()
{
    vec3 vertex = position;
    vec3 direction = normal;
    doorUv = vec2(0);
    if (mode != 0)
    {
        const vec2 corners[6] = vec2[6](
            vec2(0, 0), vec2(1, 0), vec2(1, 1), vec2(0, 0), vec2(1, 1), vec2(0, 1));
        vec2 point = corners[gl_VertexID];
        direction = vec3(0, 0, 1);
        if (mode <= 2)
        {
            vertex = vec3(mix(-0.697, 0.697, point.x), mix(0.016, 2.89, point.y), 0.083);
            doorUv = vec2(0.5 * (point.x + float(mode - 1)), point.y);
        }
        else
        {
            vertex = vec3(point.x - 0.5, point.y, 0.0);
            doorUv = point;
        }
    }
    worldPosition = vec3(model * vec4(vertex, 1));
    worldNormal = mat3(model) * direction;
    gl_Position = transform * vec4(vertex, 1);
}

#version 330 core

in vec2 uv;
uniform sampler2D ui;
uniform bool titleArt;
uniform vec2 titleMarker;
out vec4 color;

void main()
{
    if (!titleArt)
    {
        color = texture(ui, uv);
        return;
    }

    // PNG 로더의 텍스처는 아래쪽이 원점이다. uv는 이미지 왼쪽 위가 원점이다.
    vec2 sampleUv = vec2(uv.x, 1.0 - uv.y);
    color = texture(ui, sampleUv);
    if (titleMarker.x < 0.0) return;

    // 다른 버튼을 선택하면 이미지 속 첫 줄 표시를 양옆 벽 색으로 덮는다.
    vec2 imageSize = vec2(textureSize(ui, 0));
    vec2 pixel = uv * imageSize;
    if (pixel.x >= 1229.0 && pixel.x <= 1245.0 && pixel.y >= 316.0 && pixel.y <= 377.0)
    {
        vec4 left = textureLod(ui, vec2(1228.0 / imageSize.x, sampleUv.y), 0.0);
        vec4 right = textureLod(ui, vec2(1246.0 / imageSize.x, sampleUv.y), 0.0);
        color = mix(left, right, (pixel.x - 1229.0) / 16.0);
    }
    vec2 markerDistance = abs(pixel - titleMarker * imageSize);
    float halfHeight = titleMarker.x < 0.1 ? 14.0 : 25.0;
    if (markerDistance.x < 4.0 && markerDistance.y < halfHeight)
        color = vec4(0.96, 0.21, 0.24, 1.0);
}

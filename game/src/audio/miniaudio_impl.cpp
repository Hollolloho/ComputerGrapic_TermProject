// miniaudio와 stb_vorbis(OGG 해독)의 구현부를 이 파일 한 곳에서만 만든다.
// 외부 라이브러리 코드이므로 이 파일에서만 경고를 끈다.
#pragma warning(push, 0)
#define STB_VORBIS_HEADER_ONLY
#include <miniaudio/stb_vorbis.c>
#define MINIAUDIO_IMPLEMENTATION
#define MA_NO_ENCODING
#include <miniaudio/miniaudio.h>
#undef STB_VORBIS_HEADER_ONLY
#include <miniaudio/stb_vorbis.c>
#pragma warning(pop)

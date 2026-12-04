# x64 라이브러리

| 라이브러리 | 사용 파일 | 원본과 라이선스 |
|---|---|---|
| GLEW 2.3.1 | 헤더, `glew32.lib`, `glew32.dll` | [공식 소스](https://github.com/nigels-com/glew/tree/glew-2.3.1) · [라이선스](glew-2.3.1/LICENSE.txt) |
| GLFW 3.5.1 | 헤더, `glfw3.lib` | [공식 소스](https://github.com/glfw/glfw/tree/3.5.1) · [라이선스](glfw/LICENSE.md) |
| GLM 1.0.3 | `glm/` 헤더 | [공식 소스](https://github.com/g-truc/glm/tree/1.0.3) · [라이선스](glm/copying.txt) |
| miniaudio 0.11.26 | `miniaudio/miniaudio.h`, OGG 해독용 `miniaudio/stb_vorbis.c` (stb_vorbis 1.22) | [공식 소스](https://github.com/mackron/miniaudio/tree/0.11.26) · [라이선스](miniaudio/LICENSE) (퍼블릭 도메인 또는 MIT-0) · stb_vorbis는 파일 끝의 MIT 또는 퍼블릭 도메인 |
| Assimp 6.0.6 | OBJ 임포터용 헤더, `assimp-vc145-mt.lib`, `assimp-vc145-mt.dll` | [공식 릴리스](https://github.com/assimp/assimp/releases/tag/v6.0.6) · [라이선스](assimp/LICENSE) · [동봉된 라이선스](assimp/licenses/) |

GLEW·GLFW·GLM은 `Pratice_Grapic/external/`의 사본이다. Assimp는 공식 v6.0.6 소스에서 MSVC v145로 빌드했다. `ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT=OFF`, `ASSIMP_BUILD_OBJ_IMPORTER=ON`, `ASSIMP_NO_EXPORT=ON`, `BUILD_SHARED_LIBS=ON`으로 OBJ와 연결된 MTL을 읽는 범위만 포함했다.

`AEGIS.slnx`와 이 폴더를 같은 위치에 둔다. 프로젝트는 `$(SolutionDir)`로 헤더와 라이브러리 경로를 만들고, 실행 파일 옆으로 GLEW·Assimp DLL을 복사한다. 실습의 `glfw3.lib`에 맞춰 Debug와 Release에서 모두 DLL C 런타임(`/MD`)을 쓴다. 사운드는 저장소에 포함한 miniaudio(헤더 하나)로 재생하므로 따로 설치할 것이 없다. FMOD는 쓰지 않으며 [SDK 설치 안내](fmod/README.md)는 참고로만 남긴다.

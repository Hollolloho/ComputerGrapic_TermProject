#include "Shader.h"

#include <fstream>
#include <iostream>
#include <sstream>

namespace
{
	GLuint CompileShader(GLenum type, const std::filesystem::path& path)
	{
		std::ifstream file(path);
		if (!file)
		{
			std::cerr << "Could not open shader: " << path << '\n';
			return 0;
		}

		std::ostringstream buffer;
		buffer << file.rdbuf();
		const std::string source = buffer.str();
		const char* text = source.c_str();
		const GLuint shader = glCreateShader(type);
		if (!shader)
			return 0;

		glShaderSource(shader, 1, &text, nullptr);
		glCompileShader(shader);

		GLint success = GL_FALSE;
		glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
		if (success != GL_TRUE)
		{
			char log[1024]{};
			glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
			std::cerr << path << ": " << log << '\n';
			glDeleteShader(shader);
			return 0;
		}
		return shader;
	}

	// 드라이버는 셰이더를 처음 그릴 때 기계어로 바꾸므로 그 순간 프레임이 끊긴다(포탑 첫 발사, 첫 자기장 파동 등).
	// 불러올 때 점 하나 크기의 빈 삼각형을 한 번 그려 그 시간을 로딩 중으로 옮긴다. 화면에는 아무것도 남지 않는다.
	void WarmUpProgram(GLuint program)
	{
		GLuint vao = 0;
		glGenVertexArrays(1, &vao);
		glBindVertexArray(vao);
		glUseProgram(program);
		glDrawArrays(GL_TRIANGLES, 0, 3);
		glUseProgram(0);
		glBindVertexArray(0);
		glDeleteVertexArrays(1, &vao);
	}
}

GLuint LoadShaderProgram(const std::filesystem::path& vertexPath,
	const std::filesystem::path& fragmentPath)
{
	const GLuint vertex = CompileShader(GL_VERTEX_SHADER, vertexPath);
	if (!vertex)
		return 0;

	const GLuint fragment = CompileShader(GL_FRAGMENT_SHADER, fragmentPath);
	if (!fragment)
	{
		glDeleteShader(vertex);
		return 0;
	}

	const GLuint program = glCreateProgram();
	if (program)
	{
		glAttachShader(program, vertex);
		glAttachShader(program, fragment);
		// 모든 메시 VAO가 같은 순서로 위치, 법선, 텍스처 좌표를 보낸다.
		glBindAttribLocation(program, 0, "position");
		glBindAttribLocation(program, 1, "normal");
		glBindAttribLocation(program, 2, "texcoord");
		glLinkProgram(program);
	}
	glDeleteShader(vertex);
	glDeleteShader(fragment);
	if (!program)
		return 0;

	GLint success = GL_FALSE;
	glGetProgramiv(program, GL_LINK_STATUS, &success);
	if (success != GL_TRUE)
	{
		char log[1024]{};
		glGetProgramInfoLog(program, sizeof(log), nullptr, log);
		std::cerr << "Shader link failed (" << vertexPath << ", " << fragmentPath << "): " << log << '\n';
		glDeleteProgram(program);
		return 0;
	}
	WarmUpProgram(program);
	return program;
}

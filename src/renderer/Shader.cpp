#include "Shader.h"
#include <OpenGL/gl3.h>
#include <cstdio>
#include <glm/gtc/type_ptr.hpp>

void Shader::setMat4(const char* name, const glm::mat4& mat) const {
    int location = glGetUniformLocation(m_id, name);
    glUniformMatrix4fv(location, 1, GL_FALSE, glm::value_ptr(mat));
}

void Shader::setVec3(const char* name, const glm::vec3& v) const {
    int location = glGetUniformLocation(m_id, name);
    glUniform3fv(location, 1, glm::value_ptr(v));
}

Shader::Shader(const char* vertexSrc, const char* fragmentSrc) {
    unsigned int vs = compile(GL_VERTEX_SHADER, vertexSrc);
    unsigned int fs = compile(GL_FRAGMENT_SHADER, fragmentSrc);

    m_id = glCreateProgram();
    glAttachShader(m_id, vs);
    glAttachShader(m_id, fs);
    glLinkProgram(m_id);
    checkLinkErrors(m_id);

    glDeleteShader(vs);
    glDeleteShader(fs);
}

Shader::~Shader() {
    glDeleteProgram(m_id);
}

void Shader::use() const {
    glUseProgram(m_id);
}

unsigned int Shader::compile(unsigned int type, const char* src)
{
    unsigned int shader = glCreateShader(type);
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);
    checkCompileErrors(shader);
    return shader;
}

void Shader::checkCompileErrors(unsigned int shader) const {
    int success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char log[512];
        glGetShaderInfoLog(shader, 512, nullptr, log);
        std::fprintf(stderr, "셰이더 컴파일 실패:\n%s\n", log);
    }
}

void Shader::checkLinkErrors(unsigned int program) const {
    int success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        char log[512];
        glGetProgramInfoLog(program, 512, nullptr, log);
        std::fprintf(stderr, "셰이더 링크 실패:\n%s\n", log);
    }
}
#pragma once

#include <glm/glm.hpp>

class Shader{
public:
    Shader(const char* vertexSrc, const char* fragmentSrc);
    ~Shader();
void use() const;
unsigned int id() const {return m_id;}

    void setMat4(const char* name, const glm::mat4& mat) const;
    void setVec3(const char* name, const glm::vec3& v) const;

private:
    unsigned int m_id;

    unsigned int compile(unsigned int type, const char* src);
    void checkCompileErrors(unsigned int shader) const;
    void checkLinkErrors(unsigned int program) const;
};
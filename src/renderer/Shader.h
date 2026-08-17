#pragma once

class Shader{
public:
    Shader(const char* vertexSrc, const char* fragmentSrc);
    ~Shader();
void use() const;
unsigned int id() const {return m_id;}

private:
    unsigned int m_id;

    unsigned int compile(unsigned int type, const char* src);
    void checkCompileErrors(unsigned int shader) const;
    void checkLinkErrors(unsigned int program) const;
};
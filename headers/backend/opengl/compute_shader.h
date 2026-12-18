#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <string>
#include <iostream>
#include <fstream>
#include <sstream>

class ComputeShader 
{
public:
    ComputeShader() = default;
    ComputeShader(std::string shader_path);

    ~ComputeShader();
    ComputeShader(const ComputeShader&) = delete;
    ComputeShader& operator=(const ComputeShader&) = delete;

    void load(std::string shader_path);
    void use();
    void dispatch(GLuint x, GLuint y, GLuint z);
    void barrier(GLbitfield barriers) const;
    void destroy();

    GLuint getId() const { return program_id; }

    // utility uniform functions
    // ------------------------------------------------------------------------
    void setBool(const char* name, bool value) const;
    void setInt(const char* name, int value) const;
    void setFloat(const char* name, float value) const;
    void setVec3f(const char* name, glm::vec3& vector);
    void setMatrix4f(const char* name, glm::mat4& matrix);
    // ------------------------------------------------------------------------

private:
    GLuint program_id = 0;

    std::string loadSource(const std::string& filepath);
    void checkCompileErrors(unsigned int shader, std::string type);
};
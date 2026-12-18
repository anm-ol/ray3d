#include "backend/opengl/compute_shader.h"

#include <glm/gtc/type_ptr.hpp>
#include <stdexcept>

ComputeShader::ComputeShader(std::string shader_path)
{
    load(shader_path);
}

ComputeShader::~ComputeShader() { destroy(); }

void ComputeShader::load(std::string shader_path)
{
    std::string code = loadSource(shader_path);
    const char* src = code.c_str();

    // compile shader 
    GLuint shader = glCreateShader(GL_COMPUTE_SHADER);
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);
    
    // check compile errors
    checkCompileErrors(shader, "COMPUTE");

    program_id = glCreateProgram();
    glAttachShader(program_id, shader);
    glLinkProgram(program_id);

    // check linking errors
    checkCompileErrors(program_id, "PROGRAM");

    // del shader after linking
    glDeleteShader(shader);
}

void ComputeShader::use() 
{
    glUseProgram(program_id);
}

void ComputeShader::dispatch(GLuint x, GLuint y, GLuint z)
{
    glDispatchCompute(x, y, z);
}

void ComputeShader::barrier(GLbitfield barriers) const
{
    glMemoryBarrier(barriers);
}

void ComputeShader::destroy()
{   
    if (program_id)
    {
        glDeleteProgram(program_id);
        program_id = 0;
    }
}

// utility uniform functions
// ------------------------------------------------------------------------
void ComputeShader::setBool(const char* name, bool value) const
{
    glUniform1i(glGetUniformLocation(program_id, name), (int)value);
}

void ComputeShader::setInt(const char* name, int value) const
{
    glUniform1i(glGetUniformLocation(program_id, name), value);
}

void ComputeShader::setFloat(const char* name, float value) const
{
    glUniform1f(glGetUniformLocation(program_id, name), value);
}

void ComputeShader::setVec3f(const char* name, glm::vec3& vector)
{
    glUniform3f(glGetUniformLocation(program_id, name), vector.x, vector.y, vector.z);
}

void ComputeShader::setMatrix4f(const char* name, glm::mat4& matrix)
{
    glUniformMatrix4fv(glGetUniformLocation(program_id, name), 1, GL_FALSE, glm::value_ptr(matrix));
}
// ------------------------------------------------------------------------

std::string ComputeShader::loadSource(const std::string& filepath)
{
    std::ifstream file(filepath);

    if (!file.is_open())
        throw std::runtime_error(
            "Failed to open compute shader: " + filepath
        );

    std::stringstream buffer;
    buffer << file.rdbuf();

    return buffer.str();
}

void ComputeShader::checkCompileErrors(unsigned int shader, std::string type)
{
    int success;
    char infoLog[1024];
    if (type != "PROGRAM")
    {
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
        if (!success)
        {
            glGetShaderInfoLog(shader, 1024, NULL, infoLog);
            throw std::runtime_error("ERROR::SHADER_COMPILATION_ERROR of type: " + type + "\n" + infoLog);
        }
    }
    else
    {
        glGetProgramiv(shader, GL_LINK_STATUS, &success);
        if (!success)
        {
            glGetProgramInfoLog(shader, 1024, NULL, infoLog);
            throw std::runtime_error("ERROR::PROGRAM_LINKING_ERROR of type: " + type + "\n" + infoLog);
        }
    }
}
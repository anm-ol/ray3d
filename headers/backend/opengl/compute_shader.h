#pragma once

#include <glad/glad.h>
#include <string>
#include <iostream>
#include <fstream>
#include <sstream>

class ComputeShader 
{
public:
    ComputeShader() = default;
    ComputeShader(std::string shader_path)
    {
       load(shader_path);
    }

    ~ComputeShader() { destroy(); }
    ComputeShader(const ComputeShader&) = delete;
    ComputeShader& operator=(const ComputeShader&) = delete;

    void load(std::string shader_path)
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

    void use() 
    {
        glUseProgram(program_id);
    }

    void dispatch(GLuint x, GLuint y, GLuint z)
    {
        glDispatchCompute(x, y, z);
    }

    void barrier(GLbitfield barriers) const
    {
        glMemoryBarrier(barriers);
    }
    
    void destroy()
    {   
        if (program_id)
        {
            glDeleteProgram(program_id);
            program_id = 0;
        }
    }

    GLuint getId() const { return program_id; }

    // utility uniform functions
    // ------------------------------------------------------------------------
    void setBool(const char* name, bool value) const
    {
        glUniform1i(glGetUniformLocation(program_id, name), (int)value);
    }
    void setInt(const char* name, int value) const
    {
        glUniform1i(glGetUniformLocation(program_id, name), value);
    }
    void setFloat(const char* name, float value) const
    {
        glUniform1f(glGetUniformLocation(program_id, name), value);
    }

    void setVec3f(const char* name, glm::vec3& vector)
    {
        glUniform3f(glGetUniformLocation(program_id, name), vector.x, vector.y, vector.z);
    }

    void setMatrix4f(const char* name, glm::mat4& matrix)
    {
        glUniformMatrix4fv(glGetUniformLocation(program_id, name), 1, GL_FALSE, glm::value_ptr(matrix));
    }
    // ------------------------------------------------------------------------

private:
    GLuint program_id = 0;

    std::string loadSource(const std::string& filepath)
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

    void checkCompileErrors(unsigned int shader, std::string type)
    {
        int success;
        char infoLog[1024];
        if (type != "PROGRAM")
        {
            glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
            if (!success)
            {
                glGetShaderInfoLog(shader, 1024, NULL, infoLog);
                std::cout 
                    << "ERROR::SHADER_COMPILATION_ERROR of type: " 
                    << type << "\n" 
                    << infoLog << "\n -- --------------------------------------------------- -- " 
                    << std::endl;
            }
        }
        else
        {
            glGetProgramiv(shader, GL_LINK_STATUS, &success);
            if (!success)
            {
                glGetProgramInfoLog(shader, 1024, NULL, infoLog);
                std::cout 
                    << "ERROR::PROGRAM_LINKING_ERROR of type: " 
                    << type << "\n" 
                    << infoLog << "\n -- --------------------------------------------------- -- " 
                    << std::endl;
            }
        }
    }

};
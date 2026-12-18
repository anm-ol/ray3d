#include "backend/opengl/compute_buffer.h"

#include <glm/glm.hpp>

void ComputeBuffer::init(void* ptr, size_t size, GLenum usage)
{
    init(size, usage);
    setData(ptr, size);
}

void ComputeBuffer::init(size_t size, GLenum usage)
{   
    buffer_size = size;
    this->usage = usage;

    glGenBuffers(1, &buffer_id);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, buffer_id);
    glBufferData(GL_SHADER_STORAGE_BUFFER, size, nullptr, usage); // allocate gpu mem
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0); // unbind
}

void ComputeBuffer::bind(GLuint binding_id)
{
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, binding_id, buffer_id);
}

void ComputeBuffer::setData(const void* data, size_t size)
{
    if (size > buffer_size) 
    {
        resize(size);
    }
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, buffer_id);
    glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, size, data);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0); // unbind
}

void ComputeBuffer::getData(void* dest)
{
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, buffer_id);
    glGetBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, buffer_size, dest);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
}

void ComputeBuffer::resize(size_t size)
{
    buffer_size = size;
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, buffer_id);
    glBufferData(GL_SHADER_STORAGE_BUFFER, size, nullptr, usage);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
}

void ComputeBuffer::clear()
{
    glm::vec4 zero(0.0f);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, buffer_id);
    glClearBufferData(GL_SHADER_STORAGE_BUFFER, GL_RGBA32F, GL_RGBA, GL_FLOAT, &zero);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
}

void ComputeBuffer::destroy()
{
    if (buffer_id)
    {
        glDeleteBuffers(1, &buffer_id);
        buffer_id = 0;
        buffer_size = 0;
    }
}

ComputeBuffer::~ComputeBuffer() { destroy(); }

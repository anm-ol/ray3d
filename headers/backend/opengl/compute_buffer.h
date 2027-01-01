#pragma once

#include <glad/glad.h>
#include <cstddef>

class ComputeBuffer 
{
public:
    ComputeBuffer() = default;

    // init with data
    void init(void* ptr, size_t size, GLenum usage = GL_DYNAMIC_DRAW);
    void init(size_t size, GLenum usage = GL_DYNAMIC_DRAW);

    void bind(GLuint binding_id);
    void setData(const void* data, size_t size);
    void getData(void* dest);
    void resize(size_t size);
    void clear();
    void destroy();

    ~ComputeBuffer();
    ComputeBuffer(const ComputeBuffer&) = delete;
    ComputeBuffer& operator=(const ComputeBuffer&) = delete;

    GLuint getId() const { return buffer_id; }
    size_t getSize() const { return buffer_size; }

private:
    GLuint buffer_id = 0;
    size_t buffer_size = 0;
    GLenum usage = GL_DYNAMIC_DRAW;
};
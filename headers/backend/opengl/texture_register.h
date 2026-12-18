#pragma once

#include <glad/glad.h>
#include <vector>
#include "core/texture.h"

class TextureRegister
{
public:

    // register mutltiple textures
    std::vector<int> registerTextures(std::vector<Texture*>& textures);
    
    int registerTexture(Texture* texture);

    // upload all registered textures to the gpu
    void uploadTextures();

    int uploadTexture(const Texture& texture);

    void bindAll();

    void destroy();

    ~TextureRegister();

private:
    std::vector<GLuint> texture_handles; // opengl texture handles
    std::vector<Texture*> textures;
};
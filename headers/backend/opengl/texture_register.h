    #pragma once

    #include <glad/glad.h>
    #include "texture.h"

    class TextureRegister
    {
    public:

        // register mutltiple textures
        std::vector<int> registerTextures(std::vector<Texture*>& textures) 
        {   
            std::vector<int> indices;
            indices.reserve(textures.size());

            for (Texture* texture : textures)
            {
                indices.push_back(registerTexture(texture));
            }
            return indices;
        }
        
        int registerTexture(Texture* texture) 
        {
            if (!texture || texture->isEmpty())
                return -1;

            auto iterator = std::find(textures.begin(), textures.end(), texture);

            // texture already registered, return idxx
            if (iterator != textures.end())
            {
                return static_cast<int>(iterator - textures.begin());
            }

            // not found, register texture
            textures.push_back(texture);
            return static_cast<int>(textures.size() - 1);
        }

        // upload all registered textures to the gpu
        void uploadTextures()
        {
            for (const auto* texture : textures)
                uploadTexture(*texture);
        }

        int uploadTexture(const Texture& texture)
        {   
            GLuint handle_id;
            glGenTextures(1, &handle_id);

            glBindTexture(GL_TEXTURE_2D, handle_id);

            // upload texture to gpu
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, texture.getWidth(), texture.getHeight(), 0, GL_RGBA, GL_FLOAT, texture.getData());

            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

            glBindTexture(GL_TEXTURE_2D, 0);

            texture_handles.push_back(handle_id);
            return static_cast<int>(texture_handles.size() - 1);
        }

        void bindAll()
        {
            for (int index = 0; index < texture_handles.size(); index++)
            {
                glActiveTexture(GL_TEXTURE0 + index);
                glBindTexture(GL_TEXTURE_2D, texture_handles[index]);
            }
        }

        void destroy()
        {
            if (!texture_handles.empty())
                glDeleteTextures(texture_handles.size(), texture_handles.data());
            texture_handles.clear();
        }

        ~TextureRegister() { destroy(); }

    private:
        std::vector<GLuint> texture_handles; // opengl texture handles
        std::vector<Texture*> textures;
    };

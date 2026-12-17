    #pragma once

    #include <glad/glad.h>
    #include "texture.h"

    class TextureRegister
    {
    public:
        void upload(const std::vector<Texture*>& textures)
        {
            for (const auto* texture : textures)
                addTexture(*texture);
        }

        int addTexture(const Texture& texture)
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

        void bind(int index)
        {
            if (index < 0 || index > texture_handles.size()) 
                return;
                
            glActiveTexture(GL_TEXTURE0 + index);
            glBindTexture(GL_TEXTURE_2D, texture_handles[index]);
        }

        void bindAll()
        {
            for (int i = 0; i < texture_handles.size(); i++)
            {
                bind(i);
            }
        }

        void destroy()
        {
            if (!texture_handles.empty())
                glDeleteTextures(texture_handles.size(), texture_handles.data());
            texture_handles.clear();
        }


    private:
        std::vector<GLuint> texture_handles;
    };

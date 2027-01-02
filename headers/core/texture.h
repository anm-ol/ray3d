#pragma once

#include <glm/glm.hpp>
#include <vector>
#include <iostream>  
#include <algorithm>

    
struct Texture {
    Texture() = default;
    Texture(const std::string& file);

    bool isEmpty() const;
    bool load(const std::string& file);
    void clear();

    glm::vec4 sample(float u , float v, bool repeatU = true) const;

    // getters
    int getWidth() const { return w; }
    int getHeight() const { return h; }
    int getChannels() const { return c; }
    const float* getData() const { return data.data(); }

private:
    int w = 0, h = 0, c = 0;
    std::vector<float> data;

    glm::vec4 pixel(int x, int y) const;
};
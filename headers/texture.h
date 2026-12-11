#pragma once
#include <glm/glm.hpp>
    
template<typename T>
struct Texture {
    int w = 0 , h = 0 , c = 0;  
    float* data = nullptr; 

    Texture() = default;
    Texture(const char* file);
    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;
    ~Texture();

    bool load(const char* file);
    void clear();

    T sample(float u , float v, bool repeatU = false) const ;

private:
    T pixel(int column, int row) const;
    static constexpr int channelCount();
};

#include "texture.h"
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include <algorithm>
#include <cmath>
#include <type_traits>
#include <iostream>

template<typename T>
Texture<T>::Texture(const char* file) {
    load(file);
}

template<typename T>
Texture<T>::~Texture(){
    clear();
}

template <typename T>
constexpr int Texture<T>::channelCount()
{
    if constexpr (std::is_same_v<T, float>)
        return 1;
    else if constexpr (std::is_same_v<T, glm::vec3>)
        return 3;
    else    
        static_assert(std::is_same_v<T, void>, "Unsupported texture type");
}

template<typename T>
bool Texture<T>::load(const char* file) {
    int width = 0, height = 0, channels = 0;

        // set number of channels based on texture type
        constexpr int desiredChannels = channelCount();

        float* loaded = stbi_loadf(file, &width, &height, &channels, desiredChannels);
      
        if (loaded == nullptr)
        {
            std::cout << "Failed to load texture: " << file << std::endl;
            return false;
        }

        clear();
        data = loaded;
        w = width;
        h = height;
        c = desiredChannels;
        return true;
}

template<typename T>
void Texture<T>::clear() {
    stbi_image_free(data);
    data = nullptr;
    w = h = c = 0;
}

//sample function
template<typename T>    
T Texture<T>::sample(float u , float v, bool repeatU) const {

    if (!data || w <= 0 || h <= 0)
        return T{};
    if (!std::isfinite(u) || !std::isfinite(v))
        return T{};

    u = repeatU ? u - std::floor(u) : std::clamp(u, 0.0f, 1.0f); // panorama wraps horizontally //horizontal image coordinate
    v = std::clamp(v, 0.0f, 1.0f); //vertical image coordinate 

    //Horizontal coordinates wrap: u = 1.2 becomes 0.2, and u = -0.2 becomes 0.8.

    v = 1.0f - v;

    float x = u * (repeatU ? w : w - 1); 
    float y = v * (h - 1);
    int left = x;
    int top = y;
    int right = repeatU ? (left + 1) % w : std::min(left + 1, w - 1); //makes the right neighbor wrap to column 0 when the left neighbor is at the panorama’s last column
    int bottom = std::min(top + 1, h - 1);

    T topColor = glm::mix(pixel(left, top), pixel(right, top), x - left);
    T bottomColor = glm::mix(pixel(left, bottom), pixel(right, bottom), x - left);
    return glm::mix(topColor, bottomColor, y - top);
}

template<typename T>
T Texture<T>::pixel(int column, int row) const {

    if (!data || column < 0 || column >= w ||row < 0 || row >= h)
        return T{};

    int index = (row * w + column) * c;

    if constexpr (std::is_same_v<T, glm::vec3>)
    {
        return glm::vec3(data[index], data[index + 1], data[index + 2]);
    }
    else if constexpr (std::is_same_v<T, float>)
    {
        return data[index];
    }
    else
    {
        static_assert(std::is_same_v<T, float> || std::is_same_v<T, glm::vec3>, "Unsupported texture type");
    }
}

template struct Texture<glm::vec3>;
template struct Texture<float>;
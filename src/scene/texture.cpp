#include "core/texture.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

Texture::Texture(const std::string& file) {
    load(file);
}

void Texture::clear()
{
    w = h = c = 0;
    data.clear();
    data.shrink_to_fit();
}

bool Texture::isEmpty() const
{
    if (w <= 0 || h <= 0) return true;
    size_t needed = (size_t)w * h * c;
    return data.size() < needed;
}

bool Texture::load(const std::string& file) {
    int width = 0, height = 0, channels = 0;
    int desired_channels = 4;

    stbi_set_flip_vertically_on_load(true);
    float* loaded = stbi_loadf(file.c_str(), &width, &height, &channels, desired_channels);

    if (loaded == nullptr)
    {
        std::cout << "Failed to load texture: " << file << std::endl;
        return false;
    }

    clear();
    data.assign(loaded, loaded + (size_t)width * height * desired_channels);
    stbi_image_free(loaded);

    w = width;
    h = height;
    c = desired_channels;

    return true;
}

//sample function
glm::vec4 Texture::sample(float u , float v, bool repeatU) const {

    if (this->isEmpty())
        return glm::vec4(0);
    if (!std::isfinite(u) || !std::isfinite(v))
        return glm::vec4(0);

    u = repeatU ? u - std::floor(u) : std::clamp(u, 0.0f, 1.0f); // panorama wraps horizontally //horizontal image coordinate
    v = std::clamp(v, 0.0f, 1.0f); //vertical image coordinate 

    //Horizontal coordinates wrap: u = 1.2 becomes 0.2, and u = -0.2 becomes 0.8.

    float x = u * (repeatU ? w : w - 1); 
    float y = v * (h - 1);
    int left = x;
    int top = y;
    int right = repeatU ? (left + 1) % w : std::min(left + 1, w - 1); //makes the right neighbor wrap to column 0 when the left neighbor is at the panorama’s last column
    int bottom = std::min(top + 1, h - 1);

    glm::vec4 topColor = glm::mix(pixel(left, top), pixel(right, top), x - left);
    glm::vec4 bottomColor = glm::mix(pixel(left, bottom), pixel(right, bottom), x - left);
    return glm::mix(topColor, bottomColor, y - top);

}

glm::vec4 Texture::pixel(int x, int y) const {
    size_t i = (size_t(y) * w + x) * c;

    float r = data[i];
    float g = (c > 1) ? data[i + 1] : r;
    float b = (c > 2) ? data[i + 2] : r;
    float a = (c > 3) ? data[i + 3] : 1.0f;

    return glm::vec4(r, g, b, a);
}
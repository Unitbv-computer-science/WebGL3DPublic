#include "webgl3d/gl/Texture.h"

#include "webgl3d/core/Log.h"

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <stdexcept>
#include <utility>

namespace webgl3d::gl {

namespace {

void FormatsFor(int channels, bool srgb, GLenum& internalFormat, GLenum& format)
{
    switch (channels) {
    case 1: internalFormat = GL_R8; format = GL_RED; break;
    case 2: internalFormat = GL_RG8; format = GL_RG; break;
    case 3: internalFormat = srgb ? GL_SRGB8 : GL_RGB8; format = GL_RGB; break;
    default: internalFormat = srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8; format = GL_RGBA; break;
    }
}

} // namespace

Image ReadImage(const std::string& path, int desiredChannels, bool flipVertically)
{
    stbi_set_flip_vertically_on_load(flipVertically ? 1 : 0);
    Image image;
    unsigned char* data = stbi_load(path.c_str(), &image.width, &image.height, &image.channels, desiredChannels);
    if (!data) {
        throw std::runtime_error("Nu pot incarca imaginea: " + path + " (" + stbi_failure_reason() + ")");
    }
    if (desiredChannels > 0) {
        image.channels = desiredChannels;
    }
    image.pixels.assign(data, data + static_cast<std::size_t>(image.width) * image.height * image.channels);
    stbi_image_free(data);
    return image;
}

Texture2D::Texture2D(const std::string& imagePath, const TextureOptions& options)
    : path(imagePath)
{
    stbi_set_flip_vertically_on_load(options.flipVertically ? 1 : 0);
    // In WebGL2, GL_SRGB8 nu poate avea mipmap-uri generate (nu e "color-renderable"),
    // asa ca texturile sRGB se incarca mereu cu 4 canale (GL_SRGB8_ALPHA8).
    const int desired = (options.srgb && options.mipmaps) ? 4 : 0;
    unsigned char* pixels = stbi_load(imagePath.c_str(), &width, &height, &channels, desired);
    if (pixels && desired) {
        channels = desired;
    }
    if (!pixels) {
        throw std::runtime_error("Nu pot incarca textura: " + imagePath + " (" + stbi_failure_reason() + ")");
    }

    GLenum internalFormat = GL_RGBA8;
    GLenum format = GL_RGBA;
    FormatsFor(channels, options.srgb, internalFormat, format);

    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1); // randurile imaginilor RGB nu sunt aliniate la 4 octeti
    glTexImage2D(GL_TEXTURE_2D, 0, static_cast<GLint>(internalFormat), width, height, 0, format, GL_UNSIGNED_BYTE,
                 pixels);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    stbi_image_free(pixels);

    if (options.mipmaps) {
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    const GLenum minFilter = options.mipmaps ? options.minFilter : (options.minFilter == GL_NEAREST ? GL_NEAREST : GL_LINEAR);
    SetWrap(options.wrap, options.wrap);
    SetFilter(minFilter, options.magFilter);
    log::Info("Textura {} ({}x{}, {} canale)", imagePath, width, height, channels);
}

Texture2D::Texture2D(int w, int h, unsigned int internalFormat, unsigned int format, unsigned int type)
    : width(w), height(h)
{
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexImage2D(GL_TEXTURE_2D, 0, static_cast<GLint>(internalFormat), w, h, 0, format, type, nullptr);
    SetWrap(GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE);
    SetFilter(GL_LINEAR, GL_LINEAR);
}

Texture2D::~Texture2D()
{
    if (id) {
        glDeleteTextures(1, &id);
    }
}

Texture2D::Texture2D(Texture2D&& other) noexcept
    : id(std::exchange(other.id, 0u)),
      width(other.width),
      height(other.height),
      channels(other.channels),
      path(std::move(other.path))
{
}

Texture2D& Texture2D::operator=(Texture2D&& other) noexcept
{
    if (this != &other) {
        if (id) {
            glDeleteTextures(1, &id);
        }
        id = std::exchange(other.id, 0u);
        width = other.width;
        height = other.height;
        channels = other.channels;
        path = std::move(other.path);
    }
    return *this;
}

void Texture2D::Bind(unsigned int unit) const
{
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, id);
}

void Texture2D::SetWrap(unsigned int wrapS, unsigned int wrapT) const
{
    glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, static_cast<GLint>(wrapS));
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, static_cast<GLint>(wrapT));
}

void Texture2D::SetFilter(unsigned int minFilter, unsigned int magFilter) const
{
    glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, static_cast<GLint>(minFilter));
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, static_cast<GLint>(magFilter));
}

Cubemap::Cubemap(const std::array<std::string, 6>& facePaths)
{
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_CUBE_MAP, id);

    // Conventia cubemap-urilor: originea imaginii este sus, deci NU intoarcem imaginile.
    stbi_set_flip_vertically_on_load(0);
    for (unsigned int face = 0; face < 6; ++face) {
        int w = 0;
        int h = 0;
        int n = 0;
        unsigned char* pixels = stbi_load(facePaths[face].c_str(), &w, &h, &n, 3);
        if (!pixels) {
            throw std::runtime_error("Nu pot incarca fata de cubemap: " + facePaths[face]);
        }
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, 0, GL_RGB8, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
        stbi_image_free(pixels);
    }

    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
}

Cubemap::~Cubemap()
{
    if (id) {
        glDeleteTextures(1, &id);
    }
}

Cubemap::Cubemap(Cubemap&& other) noexcept
    : id(std::exchange(other.id, 0u))
{
}

Cubemap& Cubemap::operator=(Cubemap&& other) noexcept
{
    if (this != &other) {
        if (id) {
            glDeleteTextures(1, &id);
        }
        id = std::exchange(other.id, 0u);
    }
    return *this;
}

void Cubemap::Bind(unsigned int unit) const
{
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_CUBE_MAP, id);
}

} // namespace webgl3d::gl

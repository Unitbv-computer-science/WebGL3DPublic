#pragma once

#include <GLES3/gl3.h>

#include <array>
#include <string>
#include <vector>

namespace webgl3d::gl {

// O imagine incarcata in memorie (pe CPU), de exemplu pentru o fata de cubemap sau un heightmap.
struct Image {
    int width = 0;
    int height = 0;
    int channels = 0;
    std::vector<unsigned char> pixels; // randurile una dupa alta, 'channels' octeti pe pixel

    // Valoarea canalului c din pixelul (x, y), intre 0 si 1.
    float At(int x, int y, int c = 0) const
    {
        return pixels[(static_cast<std::size_t>(y) * width + x) * channels + c] / 255.0f;
    }
};

// Incarca o imagine cu stb_image. desiredChannels = 0 pastreaza numarul de canale din fisier.
// Arunca std::runtime_error daca fisierul nu poate fi citit.
Image ReadImage(const std::string& path, int desiredChannels = 0, bool flipVertically = true);

struct TextureOptions {
    bool flipVertically = true;  // imaginile au originea sus, OpenGL o are jos
    bool srgb = false;           // true pentru texturi de culoare (albedo/diffuse) cand folosim corectie gamma
    bool mipmaps = true;
    GLenum wrap = GL_REPEAT;
    GLenum minFilter = GL_LINEAR_MIPMAP_LINEAR;
    GLenum magFilter = GL_LINEAR;
};

// Textura 2D incarcata dintr-o imagine (png, jpg, tga, bmp, hdr) cu stb_image,
// sau creata goala (pentru framebuffer). Poate fi doar mutata.
class Texture2D {
public:
    Texture2D() = default;
    explicit Texture2D(const std::string& path, const TextureOptions& options = {});
    // Textura goala, de exemplu atasament pentru framebuffer.
    Texture2D(int width, int height, unsigned int internalFormat, unsigned int format, unsigned int type);
    ~Texture2D();

    Texture2D(const Texture2D&) = delete;
    Texture2D& operator=(const Texture2D&) = delete;
    Texture2D(Texture2D&& other) noexcept;
    Texture2D& operator=(Texture2D&& other) noexcept;

    // Leaga textura la unitatea de texturare 'unit' (0, 1, 2...).
    void Bind(unsigned int unit = 0) const;
    void SetWrap(unsigned int wrapS, unsigned int wrapT) const;
    void SetFilter(unsigned int minFilter, unsigned int magFilter) const;

    unsigned int Id() const { return id; }
    int Width() const { return width; }
    int Height() const { return height; }
    int Channels() const { return channels; }
    const std::string& Path() const { return path; }

private:
    unsigned int id = 0;
    int width = 0;
    int height = 0;
    int channels = 0;
    std::string path;
};

// Textura cubica (6 fete), folosita pentru skybox si reflexii.
// Ordinea fetelor: +X (right), -X (left), +Y (top), -Y (bottom), +Z (front), -Z (back).
class Cubemap {
public:
    Cubemap() = default;
    explicit Cubemap(const std::array<std::string, 6>& facePaths);
    ~Cubemap();

    Cubemap(const Cubemap&) = delete;
    Cubemap& operator=(const Cubemap&) = delete;
    Cubemap(Cubemap&& other) noexcept;
    Cubemap& operator=(Cubemap&& other) noexcept;

    void Bind(unsigned int unit = 0) const;
    unsigned int Id() const { return id; }

private:
    unsigned int id = 0;
};

} // namespace webgl3d::gl

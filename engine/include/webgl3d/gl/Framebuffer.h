#pragma once

#include "webgl3d/gl/Texture.h"

#include <optional>

namespace webgl3d::gl {

// Framebuffer cu atasamente sub forma de texturi, pentru randare in textura:
// post-procesare, umbre (doar adancime), reflexia si refractia apei.
//
//   gl::Framebuffer fbo(1024, 1024, gl::Framebuffer::Kind::DepthOnly);   // shadow map
//   fbo.Bind();  ... desenam scena ...  gl::Framebuffer::BindDefault(w, h);
//   fbo.Depth()->Bind(1);
class Framebuffer {
public:
    enum class Kind {
        ColorDepth,        // textura de culoare RGBA16F + textura de adancime
        ColorDepthStencil, // ca ColorDepth, dar adancimea are si 8 biti de stencil (DEPTH24_STENCIL8)
        DepthOnly,  // doar textura de adancime (shadow mapping)
    };

    Framebuffer(int width, int height, Kind kind = Kind::ColorDepth);
    ~Framebuffer();

    Framebuffer(const Framebuffer&) = delete;
    Framebuffer& operator=(const Framebuffer&) = delete;
    Framebuffer(Framebuffer&& other) noexcept;
    Framebuffer& operator=(Framebuffer&& other) noexcept;

    // Leaga framebuffer-ul si seteaza viewport-ul la dimensiunea lui.
    void Bind() const;
    // Revine la fereastra (framebuffer-ul 0).
    static void BindDefault(int windowWidth, int windowHeight);
    // Recreeaza atasamentele (de exemplu la redimensionarea ferestrei).
    void Resize(int width, int height);

    const Texture2D* Color() const { return color ? &*color : nullptr; }
    const Texture2D* Depth() const { return depth ? &*depth : nullptr; }
    int Width() const { return width; }
    int Height() const { return height; }
    unsigned int Id() const { return id; }

private:
    void Create();
    void Destroy();

    unsigned int id = 0;
    int width = 0;
    int height = 0;
    Kind kind = Kind::ColorDepth;
    std::optional<Texture2D> color;
    std::optional<Texture2D> depth;
};

} // namespace webgl3d::gl

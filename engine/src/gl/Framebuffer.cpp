#include "webgl3d/gl/Framebuffer.h"

#include "webgl3d/core/Log.h"

#include <GLES3/gl3.h>

#include <utility>

namespace webgl3d::gl {

Framebuffer::Framebuffer(int w, int h, Kind k)
    : width(w), height(h), kind(k)
{
    Create();
}

Framebuffer::~Framebuffer()
{
    Destroy();
}

Framebuffer::Framebuffer(Framebuffer&& other) noexcept
    : id(std::exchange(other.id, 0u)),
      width(other.width),
      height(other.height),
      kind(other.kind),
      color(std::move(other.color)),
      depth(std::move(other.depth))
{
    other.color.reset();
    other.depth.reset();
}

Framebuffer& Framebuffer::operator=(Framebuffer&& other) noexcept
{
    if (this != &other) {
        Destroy();
        id = std::exchange(other.id, 0u);
        width = other.width;
        height = other.height;
        kind = other.kind;
        color = std::move(other.color);
        depth = std::move(other.depth);
        other.color.reset();
        other.depth.reset();
    }
    return *this;
}

void Framebuffer::Create()
{
    glGenFramebuffers(1, &id);
    glBindFramebuffer(GL_FRAMEBUFFER, id);

    if (kind == Kind::ColorDepthStencil) {
        depth.emplace(width, height, GL_DEPTH24_STENCIL8, GL_DEPTH_STENCIL, GL_UNSIGNED_INT_24_8);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_TEXTURE_2D, depth->Id(), 0);
    } else {
        depth.emplace(width, height, GL_DEPTH_COMPONENT32F, GL_DEPTH_COMPONENT, GL_FLOAT);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth->Id(), 0);
    }

    if (kind != Kind::DepthOnly) {
        // RGBA16F ca atasament de culoare necesita extensia EXT_color_buffer_float,
        // activata automat de Emscripten (o au toate browserele desktop cu WebGL2).
        color.emplace(width, height, GL_RGBA16F, GL_RGBA, GL_HALF_FLOAT);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, color->Id(), 0);
    } else {
        // Shadow map. WebGL2 nu are GL_CLAMP_TO_BORDER: coordonatele din afara hartii
        // se trateaza in shader (de exemplu: if (proj.z > 1.0 || any(...)) shadow = 0.0).
        depth->SetWrap(GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE);
        const GLenum none = GL_NONE;
        glDrawBuffers(1, &none);
        glReadBuffer(GL_NONE);
    }

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        log::Error("Framebuffer incomplet ({}x{})", width, height);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Framebuffer::Destroy()
{
    color.reset();
    depth.reset();
    if (id) {
        glDeleteFramebuffers(1, &id);
        id = 0;
    }
}

void Framebuffer::Bind() const
{
    glBindFramebuffer(GL_FRAMEBUFFER, id);
    glViewport(0, 0, width, height);
}

void Framebuffer::BindDefault(int windowWidth, int windowHeight)
{
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, windowWidth, windowHeight);
}

void Framebuffer::Resize(int w, int h)
{
    if (w == width && h == height) {
        return;
    }
    Destroy();
    width = w;
    height = h;
    Create();
}

} // namespace webgl3d::gl

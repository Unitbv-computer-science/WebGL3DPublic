#include "Fluid.h"

#include <algorithm>

namespace pond {

using namespace webgl3d::proiect;

// ---------------------------------------------------------------------------------------------

SimTarget::~SimTarget()
{
    if (fbo) glDeleteFramebuffers(1, &fbo);
    if (texture) glDeleteTextures(1, &texture);
}

void SimTarget::Create(int w, int h)
{
    width = w;
    height = h;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, w, h, 0, GL_RGBA, GL_HALF_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void SimTarget::Bind() const
{
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, width, height);
}

// ---------------------------------------------------------------------------------------------

void Passes::Init()
{
    glGenVertexArrays(1, &vao); // fara atribute: varfurile se calculeaza din gl_VertexID
}

gl::Shader Passes::Load(const char* fragment) const
{
    return LoadShader(paths::Lab("shaders/quad.vert"), paths::Lab(std::string("shaders/") + fragment));
}

void Passes::Run(const gl::Shader& shader, const SimTarget& target, std::initializer_list<unsigned int> textures) const
{
    target.Bind();
    shader.Use();
    int unit = 0;
    for (unsigned int t : textures) {
        glActiveTexture(GL_TEXTURE0 + unit);
        glBindTexture(GL_TEXTURE_2D, t);
        ++unit;
    }
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}

// ---------------------------------------------------------------------------------------------

void Fluid2D::Init(int n, int dyeSize, float domainMeters)
{
    size = n;
    domain = domainMeters;
    passes.Init();
    velocity.Create(n, n);
    dye.Create(dyeSize, dyeSize);
    pressure.Create(n, n);
    ripple.Create(n, n);
    divergence.Create(n, n);
    curl.Create(n, n);

    advectShader = passes.Load("advect.frag");
    splatShader = passes.Load("splat.frag");
    curlShader = passes.Load("curl.frag");
    vorticityShader = passes.Load("vorticity.frag");
    divergenceShader = passes.Load("divergence.frag");
    pressureShader = passes.Load("pressure.frag");
    gradientShader = passes.Load("gradient.frag");
    rippleShader = passes.Load("ripple.frag");
    scaleShader = passes.Load("scale.frag");

    // unitatile de texturare ale fiecarui program (ordinea din Passes::Run)
    auto units = [](const gl::Shader& s, std::initializer_list<const char*> names) {
        s.Use();
        int i = 0;
        for (const char* name : names) s.Set(name, i++);
    };
    units(advectShader, {"uVelocity", "uSource", "uObstacles"});
    units(splatShader, {"uTarget", "uObstacles"});
    units(curlShader, {"uVelocity"});
    units(vorticityShader, {"uVelocity", "uCurl", "uObstacles"});
    units(divergenceShader, {"uVelocity", "uObstacles"});
    units(pressureShader, {"uPressure", "uDivergence", "uObstacles"});
    units(gradientShader, {"uPressure", "uVelocity", "uObstacles"});
    units(rippleShader, {"uRipple", "uObstacles"});
    units(scaleShader, {"uSource"});

    SetObstacles(std::vector<std::uint8_t>(static_cast<std::size_t>(n) * n, 0));
}

void Fluid2D::SetObstacles(const std::vector<std::uint8_t>& solid)
{
    std::vector<std::uint8_t> rgba(solid.size() * 4);
    for (std::size_t i = 0; i < solid.size(); ++i) {
        const std::uint8_t v = solid[i] ? 255 : 0;
        rgba[i * 4 + 0] = v;
        rgba[i * 4 + 1] = v;
        rgba[i * 4 + 2] = v;
        rgba[i * 4 + 3] = 255;
    }
    if (!obstacles) {
        glGenTextures(1, &obstacles);
        glBindTexture(GL_TEXTURE_2D, obstacles);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, size, size, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    } else {
        glBindTexture(GL_TEXTURE_2D, obstacles);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, size, size, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    }
}

void Fluid2D::Scale(PingPong& field, float factor)
{
    scaleShader.Use();
    scaleShader.Set("uScale", factor);
    passes.Run(scaleShader, field.Write(), {field.Read().Texture()});
    field.Swap();
}

void Fluid2D::ClearDye() { Scale(dye, 0.0f); }

void Fluid2D::ClearAll()
{
    Scale(dye, 0.0f);
    Scale(velocity, 0.0f);
    Scale(pressure, 0.0f);
    Scale(ripple, 0.0f);
}

void Fluid2D::ApplySplat(const Splat& s)
{
    splatShader.Use();
    splatShader.Set("uPoint", s.uv);
    splatShader.Set("uRadius", s.radius / domain);
    if (glm::length(s.velocity) > 0.0f) {
        splatShader.Set("uValue", glm::vec4(s.velocity, 0.0f, 0.0f));
        passes.Run(splatShader, velocity.Write(), {velocity.Read().Texture(), obstacles});
        velocity.Swap();
    }
    if (s.dye.a > 0.0f) {
        splatShader.Set("uValue", s.dye);
        passes.Run(splatShader, dye.Write(), {dye.Read().Texture(), obstacles});
        dye.Swap();
    }
    if (s.ripple != 0.0f) {
        splatShader.Set("uValue", glm::vec4(-s.ripple, 0.0f, 0.0f, 0.0f));
        splatShader.Set("uRadius", std::max(s.radius * 0.5f, 0.12f) / domain);
        passes.Run(splatShader, ripple.Write(), {ripple.Read().Texture(), obstacles});
        ripple.Swap();
    }
}

void Fluid2D::Step(float dt)
{
    dt = std::min(dt, 1.0f / 30.0f);
    const glm::vec2 texel(1.0f / static_cast<float>(size));
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);

    // 1. advectia vitezei (si vantul)
    advectShader.Use();
    advectShader.Set("uDt", dt);
    advectShader.Set("uDomain", domain);
    advectShader.Set("uDissipation", params.velocityDissipation);
    advectShader.Set("uForce", params.wind);
    passes.Run(advectShader, velocity.Write(), {velocity.Read().Texture(), velocity.Read().Texture(), obstacles});
    velocity.Swap();

    // 2. fortele: splat-urile adunate in acest cadru
    for (const Splat& s : pending) ApplySplat(s);
    pending.clear();

    // vorticity confinement: rotorul vitezei, apoi o forta care intareste vartejurile mici
    if (params.vorticity > 0.0f) {
        curlShader.Use();
        curlShader.Set("uTexel", texel);
        passes.Run(curlShader, curl, {velocity.Read().Texture()});
        vorticityShader.Use();
        vorticityShader.Set("uTexel", texel);
        vorticityShader.Set("uStrength", params.vorticity);
        vorticityShader.Set("uDt", dt);
        passes.Run(vorticityShader, velocity.Write(), {velocity.Read().Texture(), curl.Texture(), obstacles});
        velocity.Swap();
    }

    // 3. proiectia: divergenta, presiunea (Jacobi), scaderea gradientului
    divergenceShader.Use();
    divergenceShader.Set("uTexel", texel);
    passes.Run(divergenceShader, divergence, {velocity.Read().Texture(), obstacles});

    Scale(pressure, params.pressureDecay);
    pressureShader.Use();
    pressureShader.Set("uTexel", texel);
    // TODO (cerinta 2): iteratiile Jacobi pentru presiune: de params.pressureIterations ori, o trecere cu
    // pressureShader din pressure.Read() (si divergenta, obstacolele) in pressure.Write(), apoi pressure.Swap().
    // Vedeti cum se ruleaza celelalte treceri: passes.Run(shader, tinta, {texturi in ordinea unitatilor}).

    gradientShader.Use();
    gradientShader.Set("uTexel", texel);
    passes.Run(gradientShader, velocity.Write(), {pressure.Read().Texture(), velocity.Read().Texture(), obstacles});
    velocity.Swap();

    // 4. advectia cernelii cu viteza fara divergenta
    advectShader.Use();
    advectShader.Set("uDissipation", params.dyeDissipation);
    advectShader.Set("uForce", glm::vec2(0.0f));
    passes.Run(advectShader, dye.Write(), {velocity.Read().Texture(), dye.Read().Texture(), obstacles});
    dye.Swap();

    // valurelele: ecuatia undelor la 30 de pasi pe secunda (o celula pe pas, ~1.9 m/s)
    rippleClock += dt;
    rippleShader.Use();
    rippleShader.Set("uTexel", texel);
    rippleShader.Set("uDamping", params.rippleDamping);
    int steps = 0;
    while (rippleClock >= 1.0f / 30.0f && steps < 2) {
        rippleClock -= 1.0f / 30.0f;
        passes.Run(rippleShader, ripple.Write(), {ripple.Read().Texture(), obstacles});
        ripple.Swap();
        ++steps;
    }
    if (steps == 2) rippleClock = 0.0f;

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glActiveTexture(GL_TEXTURE0);
}

} // namespace pond

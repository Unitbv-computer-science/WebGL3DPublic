#include "webgl3d/gl/Shader.h"

#include "webgl3d/core/Log.h"
#include "webgl3d/core/Paths.h"

#include <GLES3/gl3.h>
#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <stdexcept>
#include <vector>

namespace webgl3d::gl {

namespace {

// WebGL2 nu are glProgramUniform*: activam temporar programul, setam valoarea
// si revenim la programul activ inainte (ca Set() sa nu schimbe starea din afara).
class ScopedProgram {
public:
    explicit ScopedProgram(GLuint program)
    {
        glGetIntegerv(GL_CURRENT_PROGRAM, &previous);
        if (static_cast<GLuint>(previous) != program) {
            glUseProgram(program);
        }
    }
    ~ScopedProgram() { glUseProgram(static_cast<GLuint>(previous)); }

private:
    GLint previous = 0;
};

// Compileaza o etapa. Intoarce 0 si scrie eroarea in consola daca esueaza.
GLuint CompileStage(GLenum stage, const std::string& path)
{
    std::string source;
    try {
        source = paths::ReadTextFile(path);
    } catch (const std::exception& e) {
        log::Error("{}", e.what());
        return 0;
    }

    GLuint shader = glCreateShader(stage);
    const char* src = source.c_str();
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);

    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        GLint length = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
        std::string info(static_cast<size_t>(std::max(length, 1)), '\0');
        glGetShaderInfoLog(shader, length, nullptr, info.data());
        log::Error("Eroare de compilare in {}:\n{}", path, info);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

} // namespace

Shader::Shader(std::string vertex, std::string fragment)
    : vertexPath(std::move(vertex)), fragmentPath(std::move(fragment))
{
    program = Build();
    if (!program) {
        throw std::runtime_error("Shader invalid: " + vertexPath + " + " + fragmentPath);
    }
}

Shader::~Shader()
{
    if (program) {
        glDeleteProgram(program);
    }
}

Shader::Shader(Shader&& other) noexcept
    : program(other.program),
      vertexPath(std::move(other.vertexPath)),
      fragmentPath(std::move(other.fragmentPath)),
      uniformCache(std::move(other.uniformCache))
{
    other.program = 0;
}

Shader& Shader::operator=(Shader&& other) noexcept
{
    if (this != &other) {
        if (program) {
            glDeleteProgram(program);
        }
        program = other.program;
        vertexPath = std::move(other.vertexPath);
        fragmentPath = std::move(other.fragmentPath);
        uniformCache = std::move(other.uniformCache);
        other.program = 0;
    }
    return *this;
}

unsigned int Shader::Build() const
{
    GLuint vs = CompileStage(GL_VERTEX_SHADER, vertexPath);
    GLuint fs = CompileStage(GL_FRAGMENT_SHADER, fragmentPath);
    const bool stagesOk = vs && fs;

    GLuint result = 0;
    if (stagesOk) {
        result = glCreateProgram();
        glAttachShader(result, vs);
        glAttachShader(result, fs);
        glLinkProgram(result);

        GLint ok = 0;
        glGetProgramiv(result, GL_LINK_STATUS, &ok);
        if (!ok) {
            GLint length = 0;
            glGetProgramiv(result, GL_INFO_LOG_LENGTH, &length);
            std::string info(static_cast<size_t>(std::max(length, 1)), '\0');
            glGetProgramInfoLog(result, length, nullptr, info.data());
            log::Error("Eroare de link pentru {} + {}:\n{}", vertexPath, fragmentPath, info);
            glDeleteProgram(result);
            result = 0;
        }
    }

    // Etapele nu mai sunt necesare dupa link.
    if (vs) glDeleteShader(vs);
    if (fs) glDeleteShader(fs);
    return result;
}

void Shader::Use() const
{
    glUseProgram(program);
}

int Shader::UniformLocation(const std::string& name) const
{
    auto it = uniformCache.find(name);
    if (it != uniformCache.end()) {
        return it->second;
    }
    const int location = glGetUniformLocation(program, name.c_str());
    uniformCache.emplace(name, location);
    return location;
}

void Shader::Set(const std::string& name, bool value) const
{
    ScopedProgram scope(program);
    glUniform1i(UniformLocation(name), value ? 1 : 0);
}

void Shader::Set(const std::string& name, int value) const
{
    ScopedProgram scope(program);
    glUniform1i(UniformLocation(name), value);
}

void Shader::Set(const std::string& name, float value) const
{
    ScopedProgram scope(program);
    glUniform1f(UniformLocation(name), value);
}

void Shader::Set(const std::string& name, const glm::vec2& value) const
{
    ScopedProgram scope(program);
    glUniform2fv(UniformLocation(name), 1, glm::value_ptr(value));
}

void Shader::Set(const std::string& name, const glm::vec3& value) const
{
    ScopedProgram scope(program);
    glUniform3fv(UniformLocation(name), 1, glm::value_ptr(value));
}

void Shader::Set(const std::string& name, const glm::vec4& value) const
{
    ScopedProgram scope(program);
    glUniform4fv(UniformLocation(name), 1, glm::value_ptr(value));
}

void Shader::Set(const std::string& name, const glm::mat3& value) const
{
    ScopedProgram scope(program);
    glUniformMatrix3fv(UniformLocation(name), 1, GL_FALSE, glm::value_ptr(value));
}

void Shader::Set(const std::string& name, const glm::mat4& value) const
{
    ScopedProgram scope(program);
    glUniformMatrix4fv(UniformLocation(name), 1, GL_FALSE, glm::value_ptr(value));
}

} // namespace webgl3d::gl

#include "webgl3d/gl/Debug.h"

#include "webgl3d/core/Log.h"

#include <GLES3/gl3.h>

namespace webgl3d::gl {

const char* ErrorName(unsigned int error)
{
    switch (error) {
    case GL_INVALID_ENUM: return "GL_INVALID_ENUM";
    case GL_INVALID_VALUE: return "GL_INVALID_VALUE";
    case GL_INVALID_OPERATION: return "GL_INVALID_OPERATION";
    case GL_INVALID_FRAMEBUFFER_OPERATION: return "GL_INVALID_FRAMEBUFFER_OPERATION";
    case GL_OUT_OF_MEMORY: return "GL_OUT_OF_MEMORY";
    default: return "eroare necunoscuta";
    }
}

void CheckErrors([[maybe_unused]] const char* where)
{
#ifndef NDEBUG
    // Raportam fiecare tip de eroare o singura data, ca sa nu umplem consola la 60 de cadre pe secunda.
    static unsigned int reported = 0;
    for (GLenum error = glGetError(); error != GL_NO_ERROR; error = glGetError()) {
        const unsigned int bit = 1u << (error & 0x1f);
        if (!(reported & bit)) {
            reported |= bit;
            log::Error("WebGL: {} ({})", ErrorName(error), where);
        }
    }
#endif
}

} // namespace webgl3d::gl

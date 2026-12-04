#pragma once

namespace webgl3d::gl {

// WebGL2 nu are glDebugMessageCallback (ca OpenGL 4.3+). In schimb, in build-ul Debug
// verificam glGetError o data pe cadru si scriem in consola browserului erorile gasite.
// Pentru depanare detaliata: extensia Spector.js sau flag-ul de link -sGL_DEBUG=1.
void CheckErrors(const char* where);

// Numele unei erori OpenGL (GL_INVALID_ENUM, GL_INVALID_OPERATION ...).
const char* ErrorName(unsigned int error);

} // namespace webgl3d::gl

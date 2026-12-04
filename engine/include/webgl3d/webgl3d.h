#pragma once

// Include tot engine-ul dintr-o data. In laboratoare: #include <webgl3d/webgl3d.h>

#include <GLES3/gl3.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "webgl3d/core/Application.h"
#include "webgl3d/core/Input.h"
#include "webgl3d/core/Log.h"
#include "webgl3d/core/Paths.h"
#include "webgl3d/gl/Buffer.h"
#include "webgl3d/gl/Framebuffer.h"
#include "webgl3d/gl/Shader.h"
#include "webgl3d/gl/Texture.h"
#include "webgl3d/procedural/PerlinNoise.h"
#include "webgl3d/renderer/GeometryGenerator.h"
#include "webgl3d/renderer/Mesh.h"
#include "webgl3d/scene/Camera.h"
#include "webgl3d/scene/Transform.h"


#if WEBGL3D_WITH_IMGUI
#include <imgui.h>
#endif

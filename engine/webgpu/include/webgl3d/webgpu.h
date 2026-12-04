#pragma once

// Tot ce folosesc laboratoarele WebGPU (L13, L14). Din engine-ul WebGL refolosim doar partile care
// lucreaza pe CPU: geometry::Box() / Grid() (MeshData) si gl::ReadImage (pixelii unei imagini).
#include "webgl3d/core/Input.h"
#include "webgl3d/core/Log.h"
#include "webgl3d/core/Paths.h"
#include "webgl3d/gl/Texture.h"
#include "webgl3d/renderer/GeometryGenerator.h"
#include "webgl3d/scene/Camera.h"
#include "webgl3d/webgpu/Utils.h"
#include "webgl3d/webgpu/WebGPUApplication.h"

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <webgpu/webgpu_cpp.h>

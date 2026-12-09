#pragma once

// Keep reference tests and benchmarks on GLM's scalar backend on every
// compiler.
#ifndef GLM_FORCE_PURE
#define GLM_FORCE_PURE
#endif
#include <glm/glm.hpp>

#include <glm/ext/matrix_integer.hpp>
#include <glm/gtc/type_ptr.hpp>

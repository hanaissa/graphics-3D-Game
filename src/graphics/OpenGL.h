#pragma once

// The game uses GLAD 2; older standalone team viewers use GLAD 1.
#if __has_include(<glad/gl.h>)
#include <glad/gl.h>
#else
#include <glad/glad.h>
#endif

#pragma once
#include <filesystem>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <initializer_list>

// Shader helpers shared by the 2D and 3D views.
namespace gl {

// Compiles and links; the type comes from the extension (.vert, .frag, .comp).
// Throws std::runtime_error with the log if anything fails.
GLuint loadProgram(std::initializer_list<std::filesystem::path> files);

void set(GLuint program, const char* name, float value);
void set(GLuint program, const char* name, int value);
void set(GLuint program, const char* name, glm::vec2 value);
void set(GLuint program, const char* name, glm::vec3 value);

} // namespace gl

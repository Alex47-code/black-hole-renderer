#pragma once
#include <filesystem>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <initializer_list>

// Utilidades de shaders compartidas por las vistas 2D y 3D.
namespace gl {

// Compila y enlaza; el tipo sale de la extensión (.vert, .frag, .comp).
// Lanza std::runtime_error con el log si algo falla.
GLuint loadProgram(std::initializer_list<std::filesystem::path> files);

void set(GLuint program, const char* name, float value);
void set(GLuint program, const char* name, int value);
void set(GLuint program, const char* name, glm::vec2 value);
void set(GLuint program, const char* name, glm::vec3 value);

} // namespace gl

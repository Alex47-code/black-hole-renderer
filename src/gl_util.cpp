#include "gl_util.h"
#include <fstream>
#include <glm/gtc/type_ptr.hpp>
#include <iterator>
#include <stdexcept>
#include <string>

namespace {

GLenum shaderType(const std::filesystem::path& path)
{
    const auto extension = path.extension();
    if (extension == ".vert") return GL_VERTEX_SHADER;
    if (extension == ".frag") return GL_FRAGMENT_SHADER;
    if (extension == ".comp") return GL_COMPUTE_SHADER;
    throw std::runtime_error("Tipo de shader desconocido: " + path.string());
}

GLuint compile(const std::filesystem::path& path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file) throw std::runtime_error("No se pudo abrir " + path.string());
    const std::string source((std::istreambuf_iterator<char>(file)), {});
    const char* text = source.c_str();

    const GLuint shader = glCreateShader(shaderType(path));
    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);
    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        glDeleteShader(shader);
        throw std::runtime_error(path.string() + ":\n" + log);
    }
    return shader;
}

} // namespace

GLuint gl::loadProgram(std::initializer_list<std::filesystem::path> files)
{
    const GLuint program = glCreateProgram();
    for (const auto& file : files) {
        const GLuint shader = compile(file);
        glAttachShader(program, shader);
        glDeleteShader(shader); // se libera de verdad cuando lo suelte el programa
    }
    glLinkProgram(program);
    GLint ok = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048];
        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        throw std::runtime_error(std::string("Error al enlazar shaders:\n") + log);
    }
    return program;
}

void gl::set(GLuint p, const char* name, float v) { glProgramUniform1f(p, glGetUniformLocation(p, name), v); }
void gl::set(GLuint p, const char* name, int v) { glProgramUniform1i(p, glGetUniformLocation(p, name), v); }
void gl::set(GLuint p, const char* name, glm::vec2 v) { glProgramUniform2fv(p, glGetUniformLocation(p, name), 1, glm::value_ptr(v)); }
void gl::set(GLuint p, const char* name, glm::vec3 v) { glProgramUniform3fv(p, glGetUniformLocation(p, name), 1, glm::value_ptr(v)); }

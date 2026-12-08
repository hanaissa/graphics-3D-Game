#include "ShaderProgram.h"

#include "../graphics/OpenGL.h"
#include <glm/gtc/type_ptr.hpp>

#include <fstream>
#include <sstream>
#include <stdexcept>

namespace stranger_things {
namespace {

std::string readShader(const std::string& path) {
    std::ifstream file(path);
    std::ostringstream source;
    if (!file || !(source << file.rdbuf()) || file.bad()) {
        throw std::runtime_error("Cannot read shader file: " + path);
    }
    return source.str();
}

GLuint compileShader(GLenum type, const std::string& source, const std::string& path) {
    const GLuint shader = glCreateShader(type);
    if (!shader) {
        throw std::runtime_error("Cannot create shader: " + path);
    }
    const char* code = source.c_str();
    glShaderSource(shader, 1, &code, nullptr);
    glCompileShader(shader);

    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (!compiled) {
        char log[4096]{};
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        glDeleteShader(shader);
        throw std::runtime_error("Shader compilation failed (" + path + "): " + log);
    }
    return shader;
}

} 

ShaderProgram::ShaderProgram(const std::string& vertexPath, const std::string& fragmentPath) {
    const auto vertexSource = readShader(vertexPath);
    const auto fragmentSource = readShader(fragmentPath);
    const GLuint vertex = compileShader(GL_VERTEX_SHADER, vertexSource, vertexPath);
    GLuint fragment = 0;
    try {
        fragment = compileShader(GL_FRAGMENT_SHADER, fragmentSource, fragmentPath);
        program_ = glCreateProgram();
        if (!program_) {
            throw std::runtime_error("Cannot create shader program");
        }
        glAttachShader(program_, vertex);
        glAttachShader(program_, fragment);
        glLinkProgram(program_);

        GLint linked = GL_FALSE;
        glGetProgramiv(program_, GL_LINK_STATUS, &linked);
        if (!linked) {
            char log[4096]{};
            glGetProgramInfoLog(program_, sizeof(log), nullptr, log);
            throw std::runtime_error("Shader linking failed (" + vertexPath +
                                     ", " + fragmentPath + "): " + log);
        }
    } catch (...) {
        if (program_) glDeleteProgram(program_);
        if (fragment) glDeleteShader(fragment);
        glDeleteShader(vertex);
        throw;
    }

    glDetachShader(program_, vertex);
    glDetachShader(program_, fragment);
    glDeleteShader(vertex);
    glDeleteShader(fragment);
}

ShaderProgram::~ShaderProgram() {
    glDeleteProgram(program_);
}

void ShaderProgram::use() const {
    glUseProgram(program_);
}

void ShaderProgram::setBool(const std::string& name, bool value) const {
    setInt(name, value ? 1 : 0);
}

void ShaderProgram::setInt(const std::string& name, int value) const {
    glUniform1i(glGetUniformLocation(program_, name.c_str()), value);
}

void ShaderProgram::setFloat(const std::string& name, float value) const {
    glUniform1f(glGetUniformLocation(program_, name.c_str()), value);
}

void ShaderProgram::setVec3(const std::string& name, const glm::vec3& value) const {
    glUniform3fv(glGetUniformLocation(program_, name.c_str()), 1, glm::value_ptr(value));
}

void ShaderProgram::setMat4(const std::string& name, const glm::mat4& value) const {
    glUniformMatrix4fv(glGetUniformLocation(program_, name.c_str()), 1, GL_FALSE,
                       glm::value_ptr(value));
}

} // namespace stranger_things

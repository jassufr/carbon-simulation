#include "render/Shader.hpp"

#include <GL/glew.h>
#include <glm/gtc/type_ptr.hpp>

#include <fstream>
#include <iostream>
#include <sstream>

namespace carbon {

namespace {
std::string readFileText(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "[Shader] Failed to open: " << path << "\n";
        return {};
    }
    std::ostringstream ss;
    ss << file.rdbuf();
    return ss.str();
}

unsigned int compileStage(GLenum type, const std::string& source, const std::string& label) {
    const unsigned int shader = glCreateShader(type);
    const char* src = source.c_str();
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);

    int ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        std::cerr << "[Shader] Compile error in " << label << ":\n" << log << "\n";
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}
} // namespace

Shader::~Shader() {
    if (program_ != 0) {
        glDeleteProgram(program_);
    }
}

Shader::Shader(Shader&& other) noexcept : program_(other.program_) {
    other.program_ = 0;
}

Shader& Shader::operator=(Shader&& other) noexcept {
    if (this != &other) {
        if (program_ != 0) {
            glDeleteProgram(program_);
        }
        program_ = other.program_;
        other.program_ = 0;
    }
    return *this;
}

bool Shader::loadFromFiles(const std::string& vertexPath, const std::string& fragmentPath) {
    const std::string vertSrc = readFileText(vertexPath);
    const std::string fragSrc = readFileText(fragmentPath);
    if (vertSrc.empty() || fragSrc.empty()) {
        return false;
    }

    const unsigned int vert = compileStage(GL_VERTEX_SHADER, vertSrc, vertexPath);
    const unsigned int frag = compileStage(GL_FRAGMENT_SHADER, fragSrc, fragmentPath);
    if (vert == 0 || frag == 0) {
        if (vert != 0) glDeleteShader(vert);
        if (frag != 0) glDeleteShader(frag);
        return false;
    }

    const unsigned int prog = glCreateProgram();
    glAttachShader(prog, vert);
    glAttachShader(prog, frag);
    glLinkProgram(prog);
    glDeleteShader(vert);
    glDeleteShader(frag);

    int ok = 0;
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetProgramInfoLog(prog, sizeof(log), nullptr, log);
        std::cerr << "[Shader] Link error (" << vertexPath << ", " << fragmentPath << "):\n" << log << "\n";
        glDeleteProgram(prog);
        return false;
    }

    if (program_ != 0) {
        glDeleteProgram(program_);
    }
    program_ = prog;
    return true;
}

void Shader::use() const {
    glUseProgram(program_);
}

void Shader::setInt(const char* name, int value) const {
    glUniform1i(glGetUniformLocation(program_, name), value);
}

void Shader::setFloat(const char* name, float value) const {
    glUniform1f(glGetUniformLocation(program_, name), value);
}

void Shader::setVec3(const char* name, const glm::vec3& value) const {
    glUniform3fv(glGetUniformLocation(program_, name), 1, glm::value_ptr(value));
}

void Shader::setVec3Array(const char* name, int count, const glm::vec3* values) const {
    glUniform3fv(glGetUniformLocation(program_, name), count, glm::value_ptr(values[0]));
}

void Shader::setMat4(const char* name, const glm::mat4& value) const {
    glUniformMatrix4fv(glGetUniformLocation(program_, name), 1, GL_FALSE, glm::value_ptr(value));
}

} // namespace carbon

#include "stdafx.h"
#include "BatchRenderer.h"
#include <algorithm>
#include <cstddef>

namespace game
{
bool BatchRenderer::Initialize(GLuint quadBuffer, std::function<void(const std::string &)> log)
{
    const char *vertex = R"(#version 330
layout(location = 0) in vec2 a_Position;
layout(location = 1) in vec4 a_Transform;
layout(location = 2) in vec3 a_Color;
out vec3 v_Color;
void main()
{
    gl_Position = vec4(a_Position * a_Transform.zw + a_Transform.xy, 0.0, 1.0);
    v_Color = a_Color;
})";
    const char *fragment = R"(#version 330
in vec3 v_Color;
layout(location = 0) out vec4 FragColor;
void main()
{
    FragColor = vec4(v_Color, 1.0);
})";

    auto compile = [&log](GLenum type, const char *source)
    {
        GLuint shader = glCreateShader(type);
        glShaderSource(shader, 1, &source, nullptr);
        glCompileShader(shader);
        GLint ok = GL_FALSE;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
        if (!ok)
        {
            char message[2048] = {};
            glGetShaderInfoLog(shader, sizeof(message), nullptr, message);
            log(std::string("batch_shader_error ") + message);
            glDeleteShader(shader);
            return GLuint(0);
        }
        return shader;
    };

    const GLuint vs = compile(GL_VERTEX_SHADER, vertex);
    const GLuint fs = compile(GL_FRAGMENT_SHADER, fragment);
    if (!vs || !fs)
    {
        if (vs)
        {
            glDeleteShader(vs);
        }
        if (fs)
        {
            glDeleteShader(fs);
        }
        return false;
    }

    program_ = glCreateProgram();
    glAttachShader(program_, vs);
    glAttachShader(program_, fs);
    glLinkProgram(program_);
    glDeleteShader(vs);
    glDeleteShader(fs);
    GLint ok = GL_FALSE;
    glGetProgramiv(program_, GL_LINK_STATUS, &ok);
    if (!ok)
    {
        char message[2048] = {};
        glGetProgramInfoLog(program_, sizeof(message), nullptr, message);
        log(std::string("batch_link_error ") + message);
        Shutdown();
        return false;
    }

    glGenVertexArrays(1, &vao_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, quadBuffer);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 2, nullptr);

    glGenBuffers(1, &instanceBuffer_);
    glBindBuffer(GL_ARRAY_BUFFER, instanceBuffer_);
    glBufferData(GL_ARRAY_BUFFER, Capacity * sizeof(RectInstance), nullptr, GL_STREAM_DRAW);

    GLint allocatedBytes = 0;
    glGetBufferParameteriv(GL_ARRAY_BUFFER, GL_BUFFER_SIZE, &allocatedBytes);
    if (!vao_ || !instanceBuffer_ ||
        allocatedBytes != static_cast<GLint>(Capacity * sizeof(RectInstance)))
    {
        log("batch_buffer_allocation_failed");
        glBindVertexArray(0);
        Shutdown();
        return false;
    }

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(RectInstance), nullptr);
    glVertexAttribDivisor(1, 1);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2,
                          3,
                          GL_FLOAT,
                          GL_FALSE,
                          sizeof(RectInstance),
                          reinterpret_cast<void *>(offsetof(RectInstance, r)));
    glVertexAttribDivisor(2, 1);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    pending_.reserve(Capacity);
    log("batch_initialized capacity=16384 instance_stride=" + std::to_string(sizeof(RectInstance)) +
        " gpu_instance_bytes=" + std::to_string(Capacity * sizeof(RectInstance)));
    return true;
}

void BatchRenderer::Shutdown()
{
    pending_.clear();
    if (instanceBuffer_)
    {
        glDeleteBuffers(1, &instanceBuffer_);
    }
    if (vao_)
    {
        glDeleteVertexArrays(1, &vao_);
    }
    if (program_)
    {
        glDeleteProgram(program_);
    }
    instanceBuffer_ = vao_ = program_ = 0;
}

void BatchRenderer::BeginFrame()
{
    stats_ = {};
}

void BatchRenderer::BeginPass(bool overlay)
{
    // The caller flushes before changing framebuffer, viewport, shader, or text state.
    overlay_ = overlay;
}

void BatchRenderer::Submit(const RectInstance &instance)
{
    if (pending_.size() == Capacity)
    {
        Flush(FlushReason::Capacity);
    }
    pending_.push_back(instance);
    ++stats_.rectangles;
}

void BatchRenderer::Flush(FlushReason reason)
{
    if (pending_.empty())
    {
        return;
    }

    const auto count = pending_.size();
    const auto bytes = count * sizeof(RectInstance);
    glUseProgram(program_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, instanceBuffer_);
    glBufferSubData(GL_ARRAY_BUFFER, 0, bytes, pending_.data());
    glDrawArraysInstanced(GL_TRIANGLES, 0, 6, static_cast<GLsizei>(count));
    glBindVertexArray(0);

    ++stats_.batches;
    if (overlay_)
    {
        ++stats_.overlayBatches;
    }
    else
    {
        ++stats_.worldBatches;
    }
    if (reason == FlushReason::Text)
    {
        ++stats_.textFlushes;
    }
    else if (reason == FlushReason::Capacity)
    {
        ++stats_.capacityFlushes;
    }
    else
    {
        ++stats_.endFlushes;
    }

    stats_.uploadBytes += bytes;
    stats_.maxBatch = (std::max)(stats_.maxBatch, static_cast<std::uint64_t>(count));
    pending_.clear();
}

void BatchRenderer::RecordMeshInstance()
{
    ++stats_.meshInstances;
}

const BatchStats &BatchRenderer::Stats() const
{
    return stats_;
}
} // namespace game

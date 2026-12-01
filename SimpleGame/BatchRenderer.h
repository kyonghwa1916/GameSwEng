#pragma once
#include "RenderMetrics.h"
#include "Dependencies/glew.h"
#include <cstddef>
#include <functional>
#include <string>
#include <vector>

namespace game
{
enum class FlushReason
{
    PassEnd,
    Text,
    Capacity
};

// Painter-order batching: never sort by color/material across overlapping objects.
class BatchRenderer
{
  public:
    bool Initialize(GLuint quadBuffer, std::function<void(const std::string &)> log);
    void Shutdown();
    void BeginFrame();
    void BeginPass(bool overlay);
    void Submit(const RectInstance &instance);
    void Flush(FlushReason reason);
    void RecordMeshInstance();
    const BatchStats &Stats() const;
    static constexpr std::size_t Capacity = 16384;

  private:
    GLuint program_ = 0, vao_ = 0, instanceBuffer_ = 0;
    bool overlay_ = false;
    std::vector<RectInstance> pending_;
    BatchStats stats_;
};
} // namespace game

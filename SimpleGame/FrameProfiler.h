#pragma once
#include "RenderMetrics.h"
#include <chrono>
#include <cstdint>
#include <fstream>
#include <string>

namespace game
{
// CPU submission / presentation statistics. These are not GPU timer-query measurements.
class FrameProfiler
{
  public:
    void Initialize(const std::wstring &baseDirectory);
    void Event(const std::string &message);
    void BeginFrame();
    void RecordDrawCall();
    void RecordTextCall();
    void EndFrame(const BatchStats &batch,
                  const MeshCacheStats &cache,
                  const FrameContext &context);
    void Shutdown();

  private:
    using Clock = std::chrono::steady_clock;
    Clock::time_point sessionStart_, intervalStart_, frameStart_, previousEnd_;
    bool started_ = false, havePreviousEnd_ = false, detailed_ = false;
    std::uint64_t frameDrawCalls_ = 0, textCalls_ = 0;
    std::uint64_t intervalDrawCalls_ = 0, intervalFrames_ = 0, frameNumber_ = 0;
    std::uint64_t intervalMin_ = 0, intervalMax_ = 0;
    std::ofstream frames_, events_, summaries_;
};
} // namespace game

#pragma once
#include <cstdint>

namespace game
{
struct RectInstance
{
    float x, y, halfWidth, halfHeight;
    float r, g, b;
};

struct BatchStats
{
    std::uint64_t rectangles = 0, batches = 0, worldBatches = 0, overlayBatches = 0;
    std::uint64_t uploadBytes = 0, endFlushes = 0, textFlushes = 0, capacityFlushes = 0;
    std::uint64_t maxBatch = 0, meshInstances = 0;
};

struct MeshCacheStats
{
    std::uint64_t hits = 0, loads = 0, builds = 0, invalid = 0;
    std::uint64_t writes = 0, failures = 0, residentBytes = 0;
};

struct FrameContext
{
    int district = 0, tutorial = 0, width = 0, height = 0;
    bool rain = false, postFx = false, memory = false;
    double worldMs = 0, postMs = 0, overlayMs = 0, swapMs = 0;
};
} // namespace game

#pragma once
#include "Dependencies/glew.h"
#include <array>
#include <string>
#include <vector>
#include <map>
#include <functional>
#include <chrono>
#include "WorldLayout.h"

namespace game
{
// Presentation-only coordinates, metres, Z up. Gameplay retains its original ground plane.
struct ArtInstance
{
    std::string mesh;
    float x = 0, y = 0, z = 0, sx = 1, sy = 1, sz = 1, yaw = 0, walk = 0, phase = 0;
    float r = 1, g = 1, b = 1, sit = 0, glow = 0;
};

class StylizedRenderer
{
  public:
    bool Initialize(std::string &error, std::function<void()> drawCounter = {});
    void Shutdown();
    void Render(const std::vector<ArtInstance> &instances,
                GLuint target,
                int width,
                int height,
                float focusX,
                float focusY,
                float hour,
                bool rain, float indoorLight = 0);
    std::array<float, 2> Project(float x, float y, float z) const;

    void ScrollZoom(double steps)
    {
        zoom_.Scroll(steps);
    }

    const CameraZoom &ZoomState() const
    {
        return zoom_;
    }

  private:
    struct Mesh
    {
        GLint first = 0;
        GLsizei count = 0;
        std::vector<std::array<float,9>> roofTriangles;
    };

    std::map<std::string, Mesh> meshes_;
    GLuint vao_ = 0, vbo_ = 0, program_ = 0, depthProgram_ = 0, shadowFbo_ = 0, shadowTexture_ = 0,
           depthBuffer_ = 0;
    std::array<float, 16> camera_{};
    std::function<void()> drawCounter_;
    CameraZoom zoom_;
    std::chrono::steady_clock::time_point previousRender_{};
};
} // namespace game

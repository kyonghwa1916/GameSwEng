#pragma once

#include <memory>
#include <string>
#include <vector>

namespace game
{
struct Vector2
{
    float x = 0;
    float y = 0;

    Vector2() = default;

    Vector2(float xValue, float yValue) : x(xValue), y(yValue)
    {
    }
};

enum class RenderPass
{
    World,
    Overlay
};

// SceneGraph owns roots; an Actor exclusively owns its children.
// Add/remove hierarchy nodes outside Update/Render. Destroy() is deferred until Update ends.
class Actor
{
  public:
    explicit Actor(std::string name);
    virtual ~Actor() = default;

    Actor(const Actor &) = delete;
    Actor &operator=(const Actor &) = delete;

    const std::string &Name() const;
    Actor *Parent() const;
    Vector2 &Position();
    const Vector2 &Position() const;
    Vector2 WorldPosition() const;
    void SetWorldPosition(Vector2 position);

    Actor &AddChild(std::unique_ptr<Actor> child);
    Actor *Find(const std::string &name);
    const std::vector<std::unique_ptr<Actor>> &Children() const;
    void Destroy();
    bool IsDestroyed() const;
    bool IsActive() const;
    bool IsVisible() const;
    bool ContainsWorldPoint(Vector2 point) const;

    bool enabled = true;
    bool visible = true;
    RenderPass pass = RenderPass::World;
    int layer = 0;
    bool sortByDepth = false;
    bool blocksMovement = false;
    Vector2 boundsMin;
    Vector2 boundsMax;

    virtual void Update(float deltaTime);
    virtual void Render() const;

  private:
    friend class SceneGraph;

    std::string name_;
    Vector2 position_;
    Actor *parent_ = nullptr;
    std::vector<std::unique_ptr<Actor>> children_;
    bool destroyed_ = false;
};
} // namespace game

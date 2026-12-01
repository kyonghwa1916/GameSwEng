#pragma once

#include "Actor.h"

namespace game
{
class SceneGraph
{
  public:
    Actor &Add(std::unique_ptr<Actor> actor);
    Actor *Find(const std::string &name);
    void Clear();
    void Update(float deltaTime);
    void Render(RenderPass pass) const;
    const Actor *BlockingAt(Vector2 point) const;

  private:
    static void UpdateBranch(Actor &actor, float deltaTime);
    static void Collect(const Actor &actor, RenderPass pass, std::vector<const Actor *> &queue);
    static void RemoveDestroyed(Actor &actor);
    static const Actor *FindBlocking(const Actor &actor, Vector2 point);

    Actor root_{"scene"};
};
} // namespace game

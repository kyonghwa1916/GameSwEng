#pragma once

#include "Actor.h"
#include <functional>

// Adapter for existing pixel drawing/gameplay; new types can derive directly from Actor.
namespace game
{
class FunctionalActor : public Actor
{
  public:
    using DrawFunction = std::function<void(const Actor &)>;
    using UpdateFunction = std::function<void(Actor &, float)>;

    FunctionalActor(std::string name, DrawFunction draw, UpdateFunction update = {});
    void Update(float deltaTime) override;
    void Render() const override;

  private:
    DrawFunction draw_;
    UpdateFunction update_;
};
} // namespace game

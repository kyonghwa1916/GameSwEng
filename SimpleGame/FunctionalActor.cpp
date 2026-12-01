#include "stdafx.h"
#include "FunctionalActor.h"

#include <utility>

namespace game
{
FunctionalActor::FunctionalActor(std::string name, DrawFunction draw, UpdateFunction update)
    : Actor(std::move(name)), draw_(std::move(draw)), update_(std::move(update))
{
}

void FunctionalActor::Update(float deltaTime)
{
    if (update_)
    {
        update_(*this, deltaTime);
    }
}

void FunctionalActor::Render() const
{
    if (draw_)
    {
        draw_(*this);
    }
}
} // namespace game

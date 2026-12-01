#include "stdafx.h"
#include "Actor.h"

#include <stdexcept>
#include <utility>

namespace game
{
Actor::Actor(std::string name) : name_(std::move(name))
{
}

const std::string &Actor::Name() const
{
    return name_;
}

Actor *Actor::Parent() const
{
    return parent_;
}

Vector2 &Actor::Position()
{
    return position_;
}

const Vector2 &Actor::Position() const
{
    return position_;
}

Vector2 Actor::WorldPosition() const
{
    const Vector2 parentPosition = parent_ ? parent_->WorldPosition() : Vector2{};
    return {parentPosition.x + position_.x, parentPosition.y + position_.y};
}

void Actor::SetWorldPosition(Vector2 position)
{
    const Vector2 parentPosition = parent_ ? parent_->WorldPosition() : Vector2{};
    position_ = {position.x - parentPosition.x, position.y - parentPosition.y};
}

Actor &Actor::AddChild(std::unique_ptr<Actor> child)
{
    if (!child || child->parent_)
    {
        throw std::invalid_argument("Actor child must have exclusive ownership.");
    }

    child->parent_ = this;
    children_.push_back(std::move(child));
    return *children_.back();
}

Actor *Actor::Find(const std::string &name)
{
    if (destroyed_)
    {
        return nullptr;
    }

    if (name_ == name)
    {
        return this;
    }

    for (auto &child : children_)
    {
        if (Actor *found = child->Find(name))
        {
            return found;
        }
    }

    return nullptr;
}

const std::vector<std::unique_ptr<Actor>> &Actor::Children() const
{
    return children_;
}

void Actor::Destroy()
{
    destroyed_ = true;
}

bool Actor::IsDestroyed() const
{
    return destroyed_;
}

bool Actor::IsActive() const
{
    return enabled && !destroyed_ && (!parent_ || parent_->IsActive());
}

bool Actor::IsVisible() const
{
    return IsActive() && visible && (!parent_ || parent_->IsVisible());
}

bool Actor::ContainsWorldPoint(Vector2 point) const
{
    const Vector2 origin = WorldPosition();
    return point.x > origin.x + boundsMin.x && point.x < origin.x + boundsMax.x &&
           point.y > origin.y + boundsMin.y && point.y < origin.y + boundsMax.y;
}

void Actor::Update(float)
{
}

void Actor::Render() const
{
}
} // namespace game

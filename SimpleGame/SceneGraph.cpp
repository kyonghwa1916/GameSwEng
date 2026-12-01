#include "stdafx.h"
#include "SceneGraph.h"

#include <algorithm>
#include <utility>

namespace game
{
Actor &SceneGraph::Add(std::unique_ptr<Actor> actor)
{
    return root_.AddChild(std::move(actor));
}

Actor *SceneGraph::Find(const std::string &name)
{
    return root_.Find(name);
}

void SceneGraph::Clear()
{
    root_.children_.clear();
}

const Actor *SceneGraph::FindBlocking(const Actor &actor, Vector2 point)
{
    if (!actor.enabled || !actor.visible || actor.destroyed_)
    {
        return nullptr;
    }

    if (actor.blocksMovement && actor.ContainsWorldPoint(point))
    {
        return &actor;
    }

    for (const auto &child : actor.children_)
    {
        if (const Actor *blocking = FindBlocking(*child, point))
        {
            return blocking;
        }
    }

    return nullptr;
}

const Actor *SceneGraph::BlockingAt(Vector2 point) const
{
    return FindBlocking(root_, point);
}

void SceneGraph::UpdateBranch(Actor &actor, float deltaTime)
{
    if (!actor.enabled || actor.destroyed_)
    {
        return;
    }

    actor.Update(deltaTime);

    if (!actor.enabled || actor.destroyed_)
    {
        return;
    }

    for (auto &child : actor.children_)
    {
        UpdateBranch(*child, deltaTime);
    }
}

void SceneGraph::RemoveDestroyed(Actor &actor)
{
    auto &children = actor.children_;
    children.erase(std::remove_if(children.begin(),
                                  children.end(),
                                  [](const std::unique_ptr<Actor> &child)
                                  {
                                      return child->destroyed_;
                                  }),
                   children.end());

    for (auto &child : children)
    {
        RemoveDestroyed(*child);
    }
}

void SceneGraph::Update(float deltaTime)
{
    UpdateBranch(root_, deltaTime);
    RemoveDestroyed(root_);
}

void SceneGraph::Collect(const Actor &actor, RenderPass pass, std::vector<const Actor *> &queue)
{
    if (!actor.enabled || !actor.visible || actor.destroyed_)
    {
        return;
    }

    if (actor.pass == pass)
    {
        queue.push_back(&actor);
    }

    for (const auto &child : actor.children_)
    {
        Collect(*child, pass, queue);
    }
}

void SceneGraph::Render(RenderPass pass) const
{
    std::vector<const Actor *> queue;
    Collect(root_, pass, queue);

    std::stable_sort(queue.begin(),
                     queue.end(),
                     [](const Actor *left, const Actor *right)
                     {
                         if (left->layer != right->layer)
                         {
                             return left->layer < right->layer;
                         }

                         // Every actor in a depth-sorted layer uses the same footpoint convention.
                         const float leftDepth = left->sortByDepth ? left->WorldPosition().y : 0;
                         const float rightDepth = right->sortByDepth ? right->WorldPosition().y : 0;
                         return leftDepth > rightDepth;
                     });

    for (const Actor *actor : queue)
    {
        if (actor->IsVisible())
        {
            actor->Render();
        }
    }
}
} // namespace game

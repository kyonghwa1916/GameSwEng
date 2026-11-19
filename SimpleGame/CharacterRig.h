#pragma once
#include <array>

namespace game
{
constexpr int CharacterBoneCount = 15;

struct RigVector
{
    float x = 0, y = 0, z = 0;
};

using RigMatrix = std::array<float, 16>;

struct RigFoot
{
    RigVector position{};
    float yaw = 0, pitch = 0;
    bool planted = true;
};

struct CharacterPose
{
    std::array<float, CharacterBoneCount * 16> bones{};
    RigFoot feet[2];
    float heading = 0, phase = 0, speed = 0, amount = 0;
};

// The bind skeleton is shared with tools/art/character_rig.py. Matrices transform
// bind-model vertices directly; root translation/yaw stay in the instance matrix.
CharacterPose SolveCharacterPose(RigVector root,
                                 float heading,
                                 float phase,
                                 float amount,
                                 float speed,
                                 const RigFoot *feet,
                                 float idleTime);

class CharacterLocomotion
{
  public:
    void Update(
        RigVector root, float seconds, bool paused, int revision = 0, float maximumSpeed = 3);

    const CharacterPose &Pose() const
    {
        return pose_;
    }

    void Reset(RigVector root, int revision = 0);

  private:
    struct FootState
    {
        RigVector anchor{}, start{}, goal{};
        float yaw = 0, startYaw = 0, goalYaw = 0, startPhase = .5f;
        long long cycle = 0;
        bool stance = true;
    };

    CharacterPose pose_{};
    FootState feet_[2];
    RigVector root_{}, stopStart_[2];
    float heading_ = 0, phase_ = .25f, stride_ = .42f, amount_ = 0, speed_ = 0, idleTime_ = 0;
    float stoppedTime_ = 1, stopAmount_ = 0;
    int revision_ = 0, firstSettle_ = 0;
    bool initialized_ = false, wasMoving_ = false;
};
} // namespace game

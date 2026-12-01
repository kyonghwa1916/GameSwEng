#include "CharacterRig.h"
#include <algorithm>
#include <cmath>

namespace game
{
namespace
{
constexpr float Pi = 3.14159265358979323846f, Tau = 2 * Pi;

RigVector Add(RigVector a, RigVector b)
{
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}

RigVector Sub(RigVector a, RigVector b)
{
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}

RigVector Mul(RigVector a, float s)
{
    return {a.x * s, a.y * s, a.z * s};
}

float Dot(RigVector a, RigVector b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

float Length(RigVector a)
{
    return std::sqrt(Dot(a, a));
}

RigVector Unit(RigVector a)
{
    return Mul(a, 1 / (std::max)(.000001f, Length(a)));
}

RigVector Cross(RigVector a, RigVector b)
{
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

float Clamp(float x, float a, float b)
{
    return (std::max)(a, (std::min)(b, x));
}

float Smooth(float x)
{
    x = Clamp(x, 0, 1);
    return x * x * (3 - 2 * x);
}

float Angle(float x)
{
    return std::atan2(std::sin(x), std::cos(x));
}

RigVector Mix(RigVector a, RigVector b, float t)
{
    return Add(a, Mul(Sub(b, a), t));
}

RigVector Rotate(RigVector p, float a)
{
    return {p.x * std::cos(a) - p.y * std::sin(a), p.x * std::sin(a) + p.y * std::cos(a), p.z};
}

RigMatrix Identity()
{
    return {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
}

RigMatrix Translate(RigVector p)
{
    auto m = Identity();
    m[12] = p.x;
    m[13] = p.y;
    m[14] = p.z;
    return m;
}

RigMatrix Product(const RigMatrix &a, const RigMatrix &b)
{
    RigMatrix m{};
    for (int c = 0; c < 4; ++c)
    {
        for (int r = 0; r < 4; ++r)
        {
            for (int k = 0; k < 4; ++k)
            {
                m[c * 4 + r] += a[k * 4 + r] * b[c * 4 + k];
            }
        }
    }
    return m;
}

RigVector Point(const RigMatrix &m, RigVector p)
{
    return {m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12],
            m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13],
            m[2] * p.x + m[6] * p.y + m[10] * p.z + m[14]};
}

RigMatrix Rotation(RigVector axis, float a)
{
    axis = Unit(axis);
    float x = axis.x, y = axis.y, z = axis.z, c = std::cos(a), s = std::sin(a), t = 1 - c;
    return {t * x * x + c,
            t * x * y + s * z,
            t * x * z - s * y,
            0,
            t * x * y - s * z,
            t * y * y + c,
            t * y * z + s * x,
            0,
            t * x * z + s * y,
            t * y * z - s * x,
            t * z * z + c,
            0,
            0,
            0,
            0,
            1};
}

RigMatrix Pivot(RigVector p, RigVector axis, float angle)
{
    return Product(Product(Translate(p), Rotation(axis, angle)), Translate(Mul(p, -1)));
}

RigMatrix Align(RigVector from, RigVector to)
{
    auto a = Unit(from), b = Unit(to);
    float d = Clamp(Dot(a, b), -1, 1);
    auto axis = Cross(a, b);
    if (Length(axis) < .00001f)
    {
        if (d > 0)
        {
            return Identity();
        }
        axis = Cross(a, {1, 0, 0});
        if (Length(axis) < .001f)
        {
            axis = Cross(a, {0, 1, 0});
        }
    }
    return Rotation(axis, std::atan2(Length(Cross(a, b)), d));
}

RigMatrix Segment(RigVector bind, RigVector restVector, RigVector posed, RigVector posedVector)
{
    // Bone length is anatomical, never a degree of freedom of the IK solver.
    return Product(Product(Translate(posed), Align(restVector, posedVector)),
                   Translate(Mul(bind, -1)));
}

RigVector NeutralFoot(RigVector root, float yaw, int i)
{
    return Add(root, Rotate({i == 0 ? -.082f : .082f, -.032f, .015f}, yaw));
}
} // namespace

CharacterPose SolveCharacterPose(RigVector root,
                                 float heading,
                                 float phase,
                                 float amount,
                                 float speed,
                                 const RigFoot *feet,
                                 float idleTime)
{
    CharacterPose pose;
    pose.heading = heading;
    pose.phase = phase;
    pose.amount = amount;
    pose.speed = speed;
    const float angle = phase * Tau, brisk = Clamp(speed / 2.1f, 0, 1);
    const float lower = (.012f + .035f * brisk) * amount;
    const float bob = std::sin(angle * 2) * .0025f * amount;
    auto pelvis = Translate({0, 0, -lower + bob});
    const float lean = (.025f + .065f * brisk) * amount;
    auto spine = Product(pelvis, Pivot({0, 0, .475f}, {1, 0, 0}, lean));
    spine = Product(spine, Pivot({0, 0, .475f}, {0, 1, 0}, std::sin(angle) * .018f * amount));
    auto head = Product(spine, Pivot({0, .005f, .69f}, {1, 0, 0}, -lean * .55f));
    if (amount < .01f)
    {
        spine = Product(spine, Pivot({0, 0, .475f}, {1, 0, 0}, std::sin(idleTime * 1.7f) * .006f));
    }
    auto put = [&](int bone, const RigMatrix &m)
    {
        std::copy(m.begin(), m.end(), pose.bones.begin() + bone * 16);
    };
    put(0, pelvis);
    put(1, spine);
    put(2, head);
    for (int i = 0; i < 2; ++i)
    {
        const float side = i == 0 ? -1.f : 1.f;
        const RigVector shoulder{side * .183f, .005f, .630f}, elbow{side * .225f, -.010f, .490f},
            wrist{side * .238f, -.020f, .397f};
        auto upper = Product(
            spine,
            Pivot(shoulder, {1, 0, 0}, -std::cos(angle) * side * (.20f + .15f * brisk) * amount));
        auto fore = Product(upper, Pivot(elbow, {1, 0, 0}, -(.09f + .16f * brisk) * amount));
        auto hand = Product(fore, Pivot(wrist, {0, 1, 0}, std::sin(angle) * side * .035f * amount));
        const int arm = i == 0 ? 3 : 6;
        put(arm, upper);
        put(arm + 1, fore);
        put(arm + 2, hand);
        RigFoot foot = feet ? feet[i] : RigFoot{NeutralFoot(root, heading, i), heading, 0, true};
        pose.feet[i] = foot;
        const RigVector footBind{side * .082f, -.032f, .015f};
        const RigVector footLocal = Rotate(Sub(foot.position, root), -heading);
        auto footRotation = Product(Rotation({0, 0, 1}, Angle(foot.yaw - heading)),
                                    Rotation({1, 0, 0}, foot.pitch));
        auto footMatrix =
            Product(Product(Translate(footLocal), footRotation), Translate(Mul(footBind, -1)));
        const RigVector hipBind{side * .082f, .008f, .405f}, kneeBind{side * .082f, -.009f, .234f},
            ankleBind{side * .082f, .010f, .094f};
        const auto hip = Point(pelvis, hipBind);
        auto ankle = Point(footMatrix, ankleBind);
        const auto delta = Sub(ankle, hip);
        float distance = (std::max)(.0001f, Length(delta));
        auto direction = Unit(delta);
        float upperLength = Length(Sub(kneeBind, hipBind)),
              lowerLength = Length(Sub(ankleBind, kneeBind));
        const float reachable = Clamp(distance,
                                      std::abs(upperLength - lowerLength) + .0001f,
                                      upperLength + lowerLength - .0001f);
        if (std::abs(reachable - distance) > .000001f)
        {
            // Release an impossible contact (sharp reversal / long frame) instead of
            // stretching the thigh and calf. Keep ankle and shoe attached to the leg.
            const auto correction = Mul(direction, reachable - distance);
            ankle = Add(ankle, correction);
            footMatrix = Product(Translate(correction), footMatrix);
            foot.position = Add(foot.position, Rotate(correction, heading));
            if (Length(correction) > .00002f)
            {
                foot.planted = false;
            }
            pose.feet[i] = foot;
            distance = reachable;
        }
        const float along =
            (upperLength * upperLength - lowerLength * lowerLength + distance * distance) /
            (2 * distance);
        const float height = std::sqrt((std::max)(0.f, upperLength * upperLength - along * along));
        RigVector bend = Sub({0, -1, 0}, Mul(direction, Dot({0, -1, 0}, direction)));
        if (Length(bend) < .001f)
        {
            bend = {1, 0, 0};
        }
        bend = Unit(bend);
        const auto knee = Add(Add(hip, Mul(direction, along)), Mul(bend, height));
        const int leg = i == 0 ? 9 : 12;
        put(leg, Segment(hipBind, Sub(kneeBind, hipBind), hip, Sub(knee, hip)));
        put(leg + 1, Segment(kneeBind, Sub(ankleBind, kneeBind), knee, Sub(ankle, knee)));
        put(leg + 2, footMatrix);
    }
    return pose;
}

void CharacterLocomotion::Reset(RigVector root, int revision)
{
    root_ = root;
    revision_ = revision;
    initialized_ = true;
    phase_ = .25f;
    amount_ = speed_ = 0;
    stride_ = .42f;
    stoppedTime_ = 1;
    wasMoving_ = false;
    RigFoot samples[2];
    for (int i = 0; i < 2; ++i)
    {
        feet_[i] = FootState{};
        feet_[i].anchor = feet_[i].start = feet_[i].goal = NeutralFoot(root, heading_, i);
        feet_[i].yaw = heading_;
        samples[i] = {feet_[i].anchor, heading_, 0, true};
    }
    pose_ = SolveCharacterPose(root, heading_, phase_, 0, 0, samples, idleTime_);
}

void CharacterLocomotion::Update(
    RigVector root, float seconds, bool paused, int revision, float maximumSpeed)
{
    if (!std::isfinite(seconds) || seconds <= 0)
    {
        return;
    }
    if (!initialized_ || revision != revision_)
    {
        Reset(root, revision);
        return;
    }
    const float dt = (std::min)(seconds, .25f);
    auto delta = Sub(root, root_);
    delta.z = 0;
    float distance = Length(delta);
    if (distance > (std::max)(.8f, maximumSpeed * seconds * 2 + .08f))
    {
        Reset(root, revision);
        return;
    }
    if (paused)
    {
        root_ = root;
        return;
    }
    idleTime_ += dt;
    bool moving = distance > .00001f;
    const float actualSpeed = distance / (std::max)(seconds, .0001f);
    speed_ += (actualSpeed - speed_) * (1 - std::exp(-10 * dt));
    if (moving)
    {
        heading_ += Angle(std::atan2(delta.x, -delta.y) - heading_) * (1 - std::exp(-18 * dt));
    }
    heading_ = Angle(heading_);
    amount_ += ((moving ? 1.f : 0.f) - amount_) * (1 - std::exp(-(moving ? 14.f : 10.f) * dt));
    stride_ += (Clamp(.32f + speed_ * .10f, .36f, .50f) - stride_) * (1 - std::exp(-8 * dt));
    RigFoot samples[2];
    if (moving)
    {
        if (!wasMoving_)
        {
            phase_ = .25f;
            stoppedTime_ = 0;
            for (int i = 0; i < 2; ++i)
            {
                feet_[i].stance = true;
                feet_[i].cycle = 0;
                feet_[i].anchor = pose_.feet[i].position;
                feet_[i].anchor.z = .015f;
            }
        }
        phase_ += distance / stride_;
        if (phase_ > 32)
        {
            const auto shift = static_cast<long long>(std::floor(phase_));
            phase_ -= float(shift);
            for (auto &f : feet_)
            {
                f.cycle -= shift;
            }
        }
        const RigVector forward{std::sin(heading_), -std::cos(heading_), 0};
        for (int i = 0; i < 2; ++i)
        {
            auto &f = feet_[i];
            const float total = phase_ + i * .5f;
            const auto cycle = static_cast<long long>(std::floor(total));
            const float p = total - std::floor(total);
            if (p < .5f)
            {
                if (!f.stance || cycle != f.cycle)
                {
                    // Skip whole cycles safely in 10x/30x presentation; no old anchor is reused.
                    f.anchor = cycle > f.cycle + 1 ? Add(NeutralFoot(root, heading_, i),
                                                         Mul(forward, stride_ * (.25f - p)))
                                                   : f.goal;
                    f.anchor.z = .015f;
                    f.yaw = f.goalYaw;
                }
                f.stance = true;
                samples[i] = {f.anchor, f.yaw, 0, true};
            }
            else
            {
                if (f.stance || cycle != f.cycle)
                {
                    f.start = pose_.feet[i].position;
                    f.start.z = .015f;
                    f.startYaw = pose_.feet[i].yaw;
                    f.startPhase = p;
                    f.stance = false;
                    f.goal =
                        Add(NeutralFoot(root, heading_, i), Mul(forward, stride_ * (1 - p + .25f)));
                    f.goalYaw = heading_;
                }
                const float t = Clamp((p - f.startPhase) / (1 - f.startPhase), 0, 1);
                const auto predicted =
                    Add(NeutralFoot(root, heading_, i), Mul(forward, stride_ * (1 - p + .25f)));
                const float steer = (1 - Smooth((t - .4f) / .45f)) * (1 - std::exp(-16 * dt));
                f.goal = Mix(f.goal, predicted, steer);
                f.goalYaw += Angle(heading_ - f.goalYaw) * steer;
                auto point = Mix(f.start, f.goal, Smooth(t));
                point.z = .015f + std::sin(Pi * t) * (.025f + .020f * Clamp(speed_ / 2.1f, 0, 1));
                samples[i] = {point,
                              f.startYaw + Angle(f.goalYaw - f.startYaw) * Smooth(t),
                              -.08f * std::sin(Tau * t),
                              false};
            }
            f.cycle = cycle;
        }
        stoppedTime_ = 0;
    }
    else
    {
        if (wasMoving_)
        {
            stoppedTime_ = 0;
            stopAmount_ = pose_.amount;
            firstSettle_ = pose_.feet[0].planted && !pose_.feet[1].planted ? 1 : 0;
            for (int i = 0; i < 2; ++i)
            {
                stopStart_[i] = pose_.feet[i].position;
            }
        }
        stoppedTime_ += dt;
        for (int i = 0; i < 2; ++i)
        {
            const auto neutral = NeutralFoot(root, heading_, i);
            const float progress = (stoppedTime_ - (i == firstSettle_ ? 0.f : .12f)) / .16f;
            auto point =
                progress <= 0 ? stopStart_[i] : Mix(stopStart_[i], neutral, Smooth(progress));
            if (progress > 0 && progress < 1)
            {
                point.z += (.025f * std::sin(Pi * progress));
            }
            const bool planted = progress >= 1 || (progress <= 0 && stopStart_[i].z < .016f);
            if (stoppedTime_ > .32f)
            {
                point = neutral;
            }
            samples[i] = {point, heading_, 0, planted};
            feet_[i].anchor = feet_[i].start = feet_[i].goal = point;
            feet_[i].yaw = heading_;
        }
    }
    const float settling =
        wasMoving_ || moving ? 0 : stopAmount_ * (1 - Smooth((stoppedTime_ - .10f) / .22f));
    pose_ = SolveCharacterPose(
        root, heading_, phase_, (std::max)(amount_, settling), speed_, samples, idleTime_);
    root_ = root;
    wasMoving_ = moving;
}
} // namespace game

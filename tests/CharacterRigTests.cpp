#include "CharacterRig.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
using namespace game;
int checks = 0;

void Check(bool v, const char *message)
{
    ++checks;
    if (!v)
    {
        std::fprintf(stderr, "FAIL: %s\n", message);
        std::exit(1);
    }
}

float Distance(RigVector a, RigVector b)
{
    return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) +
                     (a.z - b.z) * (a.z - b.z));
}

RigVector BonePoint(const CharacterPose &p, int bone, RigVector v)
{
    const float *m = p.bones.data() + bone * 16;
    return {m[0] * v.x + m[4] * v.y + m[8] * v.z + m[12],
            m[1] * v.x + m[5] * v.y + m[9] * v.z + m[13],
            m[2] * v.x + m[6] * v.y + m[10] * v.z + m[14]};
}

void CheckLegShape(const CharacterPose &p)
{
    for (int i = 0; i < 2; ++i)
    {
        const int b = 9 + i * 3;
        const float x = i ? .082f : -.082f;
        const RigVector hip{x, .008f, .405f}, knee{x, -.009f, .234f}, ankle{x, .010f, .094f};
        Check(std::abs(Distance(BonePoint(p, b, hip), BonePoint(p, b, knee)) -
                       Distance(hip, knee)) < .00001f,
              "thigh retains bind length");
        Check(std::abs(Distance(BonePoint(p, b + 1, knee), BonePoint(p, b + 1, ankle)) -
                       Distance(knee, ankle)) < .00001f,
              "shin retains bind length");
        Check(Distance(BonePoint(p, b, knee), BonePoint(p, b + 1, knee)) < .00002f,
              "knee joint stays connected");
        Check(Distance(BonePoint(p, b + 1, ankle), BonePoint(p, b + 2, ankle)) < .00002f,
              "ankle joint stays connected");
        for (int bone = b; bone < b + 3; ++bone)
        {
            for (int c = 0; c < 3; ++c)
            {
                for (int d = 0; d < 3; ++d)
                {
                    const float *m = p.bones.data() + bone * 16;
                    float dot = 0;
                    for (int r = 0; r < 3; ++r)
                    {
                        dot += m[c * 4 + r] * m[d * 4 + r];
                    }
                    Check(std::abs(dot - (c == d ? 1.f : 0.f)) < .00002f,
                          "leg and shoe transforms rotate without stretching or shearing");
                }
            }
        }
    }
}

RigVector FootWorld(const CharacterPose &p, RigVector root, int i)
{
    const float *m = p.bones.data() + (i ? 14 : 11) * 16;
    float x = i ? .082f : -.082f, y = -.032f, z = .015f;
    float a = m[0] * x + m[4] * y + m[8] * z + m[12], b = m[1] * x + m[5] * y + m[9] * z + m[13];
    return {root.x + a * std::cos(p.heading) - b * std::sin(p.heading),
            root.y + a * std::sin(p.heading) + b * std::cos(p.heading),
            root.z + m[2] * x + m[6] * y + m[10] * z + m[14]};
}

int main(int argc, char **argv)
{
    std::ofstream review;
    if (argc > 1)
    {
        review.open(argv[1]);
        Check(bool(review), "runtime review output opens");
        review << "[";
    }
    bool firstSample = true;
    for (float speed : {.30f, .42f, 2.1f})
    {
        for (int hz : {30, 60, 120})
        {
            CharacterLocomotion rig;
            RigVector root{};
            rig.Reset(root);
            auto prev = rig.Pose();
            int contacts = 0, swings = 0;
            for (int frame = 0; frame < hz * 12; ++frame)
            {
                float angle = frame < hz * 4 ? 0.f : frame < hz * 8 ? 1.5707963f : 3.1415926f;
                root.x += std::sin(angle) * speed / hz;
                root.y -= std::cos(angle) * speed / hz;
                rig.Update(root, 1.f / hz, false);
                const auto &p = rig.Pose();
                CheckLegShape(p);
                if (review && hz == 60 &&
                    ((speed == 2.1f &&
                      (frame == 60 || frame == 64 || frame == 68 || frame == 72 || frame == 241 ||
                       frame == 245 || frame == 249 || frame == 253)) ||
                     (speed == .42f && (frame == 60 || frame == 73 || frame == 86 || frame == 99))))
                {
                    if (!firstSample)
                    {
                        review << ",";
                    }
                    firstSample = false;
                    review << "{\"speed\":" << speed << ",\"frame\":" << frame
                           << ",\"heading\":" << p.heading << ",\"bones\":[";
                    for (std::size_t k = 0; k < p.bones.size(); ++k)
                    {
                        if (k)
                        {
                            review << ",";
                        }
                        review << p.bones[k];
                    }
                    review << "]}";
                }
                for (float value : p.bones)
                {
                    Check(std::isfinite(value), "finite skin matrices");
                }
                for (int i = 0; i < 2; ++i)
                {
                    Check(Distance(FootWorld(p, root, i), p.feet[i].position) < .00002f,
                          "foot skin matrix respects world target");
                    Check(p.feet[i].position.z >= .0149f, "feet do not penetrate ground");
                    if (p.feet[i].planted && prev.feet[i].planted)
                    {
                        Check(Distance(p.feet[i].position, prev.feet[i].position) < .00002f,
                              "contact foot stays fixed through movement and turns");
                        ++contacts;
                    }
                    if (!p.feet[i].planted && p.feet[i].position.z > .02f)
                    {
                        ++swings;
                    }
                    Check(Distance(p.feet[i].position, root) < .8f,
                          "foot target remains reachable near actor");
                }
                prev = p;
            }
            Check(contacts > hz && swings > hz, "both contact and lifted swing occur");
            auto paused = rig.Pose();
            rig.Update(root, .2f, true);
            Check(!std::memcmp(paused.bones.data(), rig.Pose().bones.data(), sizeof(paused.bones)),
                  "modal pause freezes pose");
            float phase = rig.Pose().phase;
            for (int i = 0; i < hz; ++i)
            {
                rig.Update(root, 1.f / hz, false);
                CheckLegShape(rig.Pose());
            }
            Check(rig.Pose().phase == phase, "stationary actor does not advance walk cycle");
            Check(rig.Pose().amount < .001f, "stopping blends to idle");
            Check(rig.Pose().feet[0].planted && rig.Pose().feet[1].planted,
                  "both feet settle at stop");
            root.x += 15;
            rig.Update(root, 1.f / hz, false);
            Check(rig.Pose().amount == 0, "teleport resets stale contacts");
            rig.Update(root, 1.f / hz, false, 7);
            Check(rig.Pose().amount == 0, "generation change resets visual state");
        }
    }
    // Severe reversal / time-accelerated movement / a stalled frame must never scale anatomy.
    for (float speed : {2.1f, 12.6f})
    {
        for (float dt : {1.f / 60, .1f, .25f})
        {
            CharacterLocomotion rig;
            RigVector root{};
            rig.Reset(root);
            for (int frame = 0; frame < 120; ++frame)
            {
                const float direction = frame % 12 < 6 ? 1.f : -1.f;
                root.y += speed * dt * direction;
                rig.Update(root, dt, false, 0, speed);
                CheckLegShape(rig.Pose());
            }
        }
    }
    for (float yaw : {0.f, 1.5707963f, 3.1415926f})
    {
        RigFoot impossible[2] = {{{-2, -2, .015f}, 0, 0, true}, {{2, 2, .015f}, 0, 0, true}};
        const auto pose = SolveCharacterPose({}, yaw, .25f, 1, 2.1f, impossible, 0);
        CheckLegShape(pose);
        Check(!pose.feet[0].planted && !pose.feet[1].planted,
              "unreachable contacts release rather than stretching anatomy");
    }
    if (review)
    {
        review << "]";
    }
    std::printf("PASS: %d locomotion checks (fixed limb lengths and joint continuity, NPC/player "
                "speeds, 30/60/120Hz, contact, turns, "
                "stops, pause, teleport)\n",
                checks);
}

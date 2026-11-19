#include "CharacterRig.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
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

RigVector FootWorld(const CharacterPose &p, RigVector root, int i)
{
    const float *m = p.bones.data() + (i ? 14 : 11) * 16;
    float x = i ? .082f : -.082f, y = -.032f, z = .015f;
    float a = m[0] * x + m[4] * y + m[8] * z + m[12], b = m[1] * x + m[5] * y + m[9] * z + m[13];
    return {root.x + a * std::cos(p.heading) - b * std::sin(p.heading),
            root.y + a * std::sin(p.heading) + b * std::cos(p.heading),
            root.z + m[2] * x + m[6] * y + m[10] * z + m[14]};
}

int main()
{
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
    std::printf("PASS: %d locomotion checks (NPC/player speeds, 30/60/120Hz, contact, turns, "
                "stops, pause, teleport)\n",
                checks);
}

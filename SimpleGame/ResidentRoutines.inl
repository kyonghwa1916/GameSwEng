// Physical routines are derived from online game time; they never consult wall time.
// Each role owns a home lot, inherited by its successor without inheriting personal bonds.
struct ResidentHome
{
    game::Vector2 house;
    const char *address;
};

const ResidentHome residentHomes[] = {{{-320, -290}, "마을마당 서쪽집"},
                                      {{320, -290}, "마을마당 동쪽집"},
                                      {{-320, -290}, "생활거리 서쪽집"},
                                      {{320, -290}, "생활거리 동쪽집"},
                                      {{-320, -290}, "들녘길 작업집"},
                                      {{-320, -290}, "과수언덕 돌담집"},
                                      {{-320, -290}, "농가마당 꽃집"}};

struct ResidentRoutine
{
    std::vector<game::Vector2> route;
    std::size_t next = 0;
    int phase = -1, day = -1, visits = 0;
    float rest = 0;
    game::Vector2 destination;
    bool atHome = false;
};

ResidentRoutine residentRoutines[7];

game::Vector2 ResidentPorch(int i)
{
    return {residentHomes[i].house.x, residentHomes[i].house.y - 30};
}

int ResidentPhase(int resident = -1)
{
    // The slower elder needs a small head start to finish the longest home route.
    if (resident == 6 && clockTime >= 19.f)
    {
        return 5;
    }
    return clockTime < 10   ? 0
           : clockTime < 12 ? 1
           : clockTime < 14 ? 2
           : clockTime < 17 ? 3
           : clockTime < 20 ? 4
                            : 5;
}

const char *ResidentActivity(int i)
{
    static const char *work[] = {
        "공동밭 일", "종묘 기록", "상회 일", "부엌 준비", "도구 점검", "과수원 돌봄", "꽃밭 돌봄"};
    const int phase = ResidentPhase(i);
    return tutorialStage < 8            ? "새 이웃 기다림"
           : phase == 0                 ? work[i]
           : phase == 1                 ? "일터 주변 산책"
           : phase == 2                 ? "마당에서 점심 휴식"
           : phase == 3                 ? work[i]
           : phase == 4                 ? "이웃집과 동네 산책"
           : residentRoutines[i].atHome ? "집 앞에서 휴식"
                                        : "집으로 돌아가는 중";
}

// Independent of district visibility: residents also navigate unloaded districts.
// Inflate solid footprints so their bodies do not cut through a wall or corner.
bool ResidentWalkable(int map, game::Vector2 p, float margin = 10)
{
    if (p.x < -570 || p.x > 570 || p.y < -420 || p.y > 420)
    {
        return false;
    }
    if (p.y >= 155 - margin && p.y <= 305 + margin &&
        ((p.x >= -480 - margin && p.x <= -75 + margin) ||
         (p.x >= 75 - margin && p.x <= 480 + margin)))
    {
        return false;
    }
    for (int i = 0; i < 7; ++i)
    {
        const auto h = residentHomes[i].house;
        if (residents[i].map == map && p.x >= h.x - 62 - margin && p.x <= h.x + 62 + margin &&
            p.y >= h.y - margin && p.y <= h.y + 90 + margin)
        {
            return false;
        }
    }
    return true;
}

// Four-neighbour breadth-first routes cannot cut diagonally through building corners.
// All routine destinations lie on this 20-unit grid; the last short segment preserves
// a resident's exact position when their activity changes in the middle of a step.
std::vector<game::Vector2> ResidentRoute(int map, game::Vector2 start, game::Vector2 goal)
{
    const int width = 57, height = 43, count = width * height;
    auto point = [width](int index) -> game::Vector2
    {
        return {-560.f + index % width * 20.f, -420.f + index / width * 20.f};
    };
    auto nearest = [&](game::Vector2 p)
    {
        int best = -1;
        float distance = 1e20f;
        for (int n = 0; n < count; ++n)
        {
            const auto v = point(n);
            const float d = std::hypot(v.x - p.x, v.y - p.y);
            if (d < distance && ResidentWalkable(map, v))
            {
                distance = d;
                best = n;
            }
        }
        return best;
    };
    if (!ResidentWalkable(map, start) || !ResidentWalkable(map, goal))
    {
        return {};
    }
    const int first = nearest(start), last = nearest(goal);
    if (first < 0 || last < 0)
    {
        return {};
    }
    std::array<int, count> previous;
    previous.fill(-1);
    std::vector<int> queue{first};
    previous[first] = first;
    for (std::size_t at = 0; at < queue.size() && previous[last] < 0; ++at)
    {
        const int current = queue[at];
        const int offsets[] = {-1, 1, -width, width};
        for (int offset : offsets)
        {
            const int next = current + offset;
            if (next < 0 || next >= count || previous[next] >= 0 ||
                (std::abs(offset) == 1 && next / width != current / width) ||
                !ResidentWalkable(map, point(next)))
            {
                continue;
            }
            previous[next] = current;
            queue.push_back(next);
        }
    }
    if (previous[last] < 0)
    {
        return {};
    }
    std::vector<game::Vector2> route;
    for (int n = last; n != first; n = previous[n])
    {
        route.push_back(point(n));
    }
    route.push_back(point(first));
    std::reverse(route.begin(), route.end());
    route.push_back(goal);
    return route;
}

game::Vector2 ResidentDestination(int i, int phase, int visits)
{
    const auto home = ResidentPorch(i);
    const float side = i == 1 || i == 3 ? 1.f : -1.f;
    const int variant = (i * 11 + g_Life.calendarDay * 3 + visits) % 3;
    const game::Vector2 work{residents[i].x, residents[i].y};
    if (phase == 5)
    {
        return home;
    }
    if (phase == 0 || phase == 3)
    {
        return visits % 2 == 0 ? work : game::Vector2{work.x + (variant - 1) * 40.f, 100};
    }
    if (phase == 1)
    {
        return {side * (220 + variant * 40.f), variant % 2 ? 20.f : 100.f};
    }
    if (phase == 2)
    {
        return {side * (60 + variant * 40.f), 40};
    }
    // Each resident has a different walking loop, including the neighbour's front path.
    return variant == 0   ? game::Vector2{-home.x, -340}
           : variant == 1 ? game::Vector2{side * 440, -100}
                          : game::Vector2{side * 180, -140};
}

void ResetResidentRoutines()
{
    for (int i = 0; i < 7; ++i)
    {
        residentRoutines[i] = ResidentRoutine{};
        npcWalking[i] = false;
        if (auto *actor = g_Scene.Find(residents[i].name))
        {
            actor->Position() = tutorialStage < 8 ? game::Vector2{residents[i].x, residents[i].y}
                                                  : ResidentDestination(i, ResidentPhase(i), 0);
            residentRoutines[i].destination = actor->Position();
            const auto p = actor->Position(), porch = ResidentPorch(i);
            residentRoutines[i].atHome = std::hypot(p.x - porch.x, p.y - porch.y) < 2;
        }
    }
}

void TickResident(int i, game::Actor &actor, float dt)
{
    if (dt <= 0)
    {
        return; // Preserve walking state during render-only Update(0).
    }
    npcWalking[i] = false;
    if (tutorialStage < 8 || !g_PlayerActor.IsActive() || LifeModal() || QuestModal() || journal ||
        helpOpen || confirmReset || confirmExit || memoryView >= 0 || pendingChoice >= 0)
    {
        return;
    }
    auto &routine = residentRoutines[i];
    const int phase = ResidentPhase(i);
    const bool changed = routine.phase != phase || routine.day != g_Life.calendarDay;
    // Routes consume the same active seconds as the life clock. Using the player's
    // movement clamp would make residents miss their evening at a low frame rate.
    const float elapsed =
        static_cast<float>(g_LifeFrameSeconds >= 0 ? g_LifeFrameSeconds : dt) * lifeTimeScale;
    if (changed)
    {
        routine.phase = phase;
        routine.day = g_Life.calendarDay;
        routine.visits = 0;
        routine.rest = 0;
        routine.route.clear();
        routine.atHome = false;
    }
    if (routine.next >= routine.route.size() && !changed)
    {
        routine.rest -= elapsed;
        if (phase == 5 || routine.rest > 0)
        {
            return;
        }
        ++routine.visits;
    }
    if (changed || routine.next >= routine.route.size())
    {
        routine.destination = ResidentDestination(i, phase, routine.visits);
        routine.route = ResidentRoute(residents[i].map, actor.Position(), routine.destination);
        routine.next = 0;
        routine.rest = 3.f + (i + routine.visits) % 4;
    }
    float remaining = elapsed * (i == 6 ? 30.f : 42.f);
    while (remaining > 0 && routine.next < routine.route.size())
    {
        const auto target = routine.route[routine.next];
        const auto current = actor.Position();
        const float dx = target.x - current.x, dy = target.y - current.y;
        const float distance = std::hypot(dx, dy);
        if (distance < .01f)
        {
            ++routine.next;
            continue;
        }
        const float step = (std::min)(remaining, distance);
        actor.Position() = {current.x + dx / distance * step, current.y + dy / distance * step};
        remaining -= step;
        npcWalking[i] = true;
    }
    const auto p = actor.Position(), porch = ResidentPorch(i);
    routine.atHome = std::hypot(p.x - porch.x, p.y - porch.y) < 2;
}

bool TryResidentHome()
{
    for (int i = 0; i < 7; ++i)
    {
        const auto porch = game::WorldPoint(residents[i].map, ResidentPorch(i));
        if (residents[i].map == district && Near(porch.x, porch.y, 60))
        {
            ShowLifeMessage(g_Life.ResidentName(i) + "의 집 · " + ResidentActivity(i) +
                                ". [B] → [4]에서 이웃의 생활 동선을 확인할 수 있습니다.",
                            false);
            return true;
        }
    }
    return false;
}

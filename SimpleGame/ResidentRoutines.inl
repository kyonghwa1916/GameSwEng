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

// Role-specific routes, pace and daily timing share the existing life clock/navigation.
struct ResidentMovementProfile
{
    float speed, pause, pauseVariation;
    float phaseEnds[5];
    game::Vector2 stops[6]; // work, work stop, lookout, errand, lunch, evening
    int circuit[4];
    const char *walkActivity, *lunchActivity, *eveningActivity;
};

const ResidentMovementProfile residentMovement[] = {
    {40, 2.4f, 1.8f, {9.7f,11.8f,13.4f,16.7f,19.6f},
     {{-160,80},{-100,-80},{-240,-120},{-400,20},{-60,40},{-440,-100}},
     {1,2,3,0}, "공동밭과 회관 둘러보기", "회관 앞에서 점심", "마을 서쪽 길 순찰"},
    {34, 6, 3, {10.5f,12.4f,14.1f,17.5f,20.2f},
     {{160,80},{220,40},{320,40},{380,100},{180,40},{320,-340}},
     {1,2,1,3}, "모종을 살피며 짧게 걷기", "관찰 메모를 쓰며 휴식", "종묘점 앞길 정리"},
    {52, 2, 1.5f, {10.2f,11.5f,13.1f,17.8f,20.4f},
     {{-160,80},{-300,100},{-420,40},{-240,-100},{-100,40},{-320,-340}},
     {1,0,1,2}, "상회와 보관함 오가기", "상회 앞에서 짧은 식사", "출하 물품 정리"},
    {46, 4, 2, {9.4f,11.3f,13.8f,16.3f,19.8f},
     {{160,80},{300,60},{380,40},{180,-80},{80,40},{320,-340}},
     {3,1,0,2}, "부엌과 식탁 사이 오가기", "식탁을 살피며 점심", "식사 뒤 마당 산책"},
    {58, 1.4f, 1.2f, {10,12,13.5f,17,20},
     {{-160,80},{-300,40},{-440,-120},{-120,-180},{-60,40},{-440,-340}},
     {2,1,3,0}, "도구 점검 동선 순회", "작업장 앞에서 잠깐 휴식", "바깥 작업길 점검"},
    {38, 5, 2.4f, {9.8f,12.6f,14.4f,16.8f,19.5f},
     {{-160,80},{0,140},{160,100},{360,20},{220,40},{-440,-120}},
     {1,2,3,2}, "과수원 가장자리 관찰", "나무 곁에서 느긋한 점심", "과수원 서쪽 길 산책"},
    {30, 8, 3, {9.2f,11.6f,14,16,19},
     {{-160,80},{-300,60},{-380,-100},{-180,-140},{-60,40},{-320,-340}},
     {1,0,3,0}, "꽃밭 곁에서 천천히 걷기", "마당에서 길게 쉬기", "집 근처 꽃밭 돌아보기"}
};

int ResidentPhase(int resident = -1)
{
    if (clockTime < 6) return 5;
    const auto &profile = residentMovement[resident >= 0 ? resident : 0];
    for (int phase = 0; phase < 5; ++phase)
        if (clockTime < profile.phaseEnds[phase]) return phase;
    return 5;
}

float ResidentPause(int i, int phase, int visits)
{
    const auto &profile = residentMovement[i];
    // Small deterministic variation avoids synchronized stops without per-frame randomness.
    const float variation = ((i * 17 + g_Life.calendarDay * 7 + visits * 13) % 5) / 4.f;
    return (profile.pause + profile.pauseVariation * variation) * (phase == 2 ? 1.8f : 1.f);
}

const char *ResidentActivity(int i)
{
    static const char *work[] = {
        "공동밭 일", "종묘 기록", "상회 일", "부엌 준비", "도구 점검", "과수원 돌봄", "꽃밭 돌봄"};
    const int phase = ResidentPhase(i);
    const auto &profile = residentMovement[i];
    return tutorialStage < 8            ? "동네에서 짧은 산책"
           : phase == 0                 ? work[i]
           : phase == 1                 ? profile.walkActivity
           : phase == 2                 ? profile.lunchActivity
           : phase == 3                 ? work[i]
           : phase == 4                 ? profile.eveningActivity
           : residentRoutines[i].atHome ? "집 앞에서 휴식"
                                        : "집으로 돌아가는 중";
}

bool PlayerSharesOutside();
std::vector<game::Vector2> NearbyPeople(int mover,int map)
{
    std::vector<game::Vector2> people;
    for(int i=0;i<7;++i) if(i!=mover && (map<0 || residents[i].map==map))
    {
        const auto *actor=g_Scene.Find(residents[i].name);
        if(actor && actor->IsVisible()) people.push_back(actor->WorldPosition());
    }
    if(mover>=0 && g_PlayerActor.IsActive() && PlayerSharesOutside())
        people.push_back({g_PlayerX,g_PlayerY});
    return people;
}
bool PeopleBlockMove(int mover,game::Vector2 from,game::Vector2 to)
{
    for(const auto &center:NearbyPeople(mover,mover>=0?residents[mover].map:-1))
        if(game::ApproachesPerson(from,to,center)) return true;
    return false;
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
    if(game::TreeBlocks(game::WorldPoint(map,p),margin)) return false;
    for(const auto &bench:benches)
        if(map==bench.map && std::fabs(p.x-bench.point.x)<49 && std::fabs(p.y-bench.point.y)<18) return false;
    return true;
}

bool ResidentSegment(int map, game::Vector2 a, game::Vector2 b)
{
    const int steps=static_cast<int>(std::hypot(b.x-a.x,b.y-a.y)/4)+1;
    for(int n=1;n<=steps;++n)
        if(!ResidentWalkable(map,{a.x+(b.x-a.x)*n/steps,a.y+(b.y-a.y)*n/steps})) return false;
    return true;
}

// Four-neighbour breadth-first routes cannot cut diagonally through building corners.
// All routine destinations lie on this 20-unit grid; the last short segment preserves
// a resident's exact position when their activity changes in the middle of a step.
std::vector<game::Vector2> ResidentRoute(int map, game::Vector2 start, game::Vector2 goal, int mover=-2)
{
    const auto people=mover>=0?NearbyPeople(mover,map):std::vector<game::Vector2>{};
    auto clear=[&](game::Vector2 local) {
        if(!ResidentWalkable(map,local)) return false;
        const auto world=game::WorldPoint(map,local);
        for(const auto &person:people)
            if(std::hypot(world.x-person.x,world.y-person.y)<2*game::PersonBodyRadius+2) return false;
        return true;
    };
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
            if (d < distance && clear(v))
            {
                distance = d;
                best = n;
            }
        }
        return best;
    };
    if (!ResidentWalkable(map, start) || !clear(goal))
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
        const float dx=goal.x-start.x,dy=goal.y-start.y;
        const bool horizontal=std::fabs(dx)>std::fabs(dy);
        const int right=horizontal?(dx>0?-width:width):(dy>0?1:-1);
        const int forward=horizontal?(dx>0?1:-1):(dy>0?width:-width);
        const int offsets[] = {right,forward,-right,-forward};
        for (int offset : offsets)
        {
            const int next = current + offset;
            if (next < 0 || next >= count || previous[next] >= 0 ||
                (std::abs(offset) == 1 && next / width != current / width) ||
                !clear(point(next)) ||
                !ResidentSegment(map,point(current),point(next)))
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
    auto previousPoint=start;
    for(const auto &v:route) { if(!ResidentSegment(map,previousPoint,v)) return {}; previousPoint=v; }
    return route;
}

game::Vector2 RawResidentDestination(int i, int phase, int visits)
{
    const auto &profile = residentMovement[i];
    if(tutorialStage<8) {
        const game::Vector2 offsets[]={{-28,0},{0,28},{28,0},{0,-28}};
        const auto d=offsets[(visits+i)%4];
        return {residents[i].x+d.x,residents[i].y+d.y};
    }
    if (phase == 5) return ResidentPorch(i);
    if (phase == 0 || phase == 3)
        return profile.stops[visits % 3 == 1 ? 1 : visits % 3 == 2 ? 3 : 0];
    if (phase == 1)
        return profile.stops[profile.circuit[(visits + g_Life.calendarDay + i) % 4]];
    if (phase == 2)
        return profile.stops[4];
    // Evening loops stay purposeful and close with a stop at the resident's porch.
    return visits % 3 == 2 ? ResidentPorch(i) : profile.stops[visits % 3 == 0 ? 5 : 3];
}

game::Vector2 ResidentDestination(int i, int phase, int visits)
{
    const auto goal=RawResidentDestination(i,phase,visits);
    if(ResidentWalkable(residents[i].map,goal)) return goal;
    for(int radius=20;radius<=100;radius+=20)
        for(const auto d:std::vector<game::Vector2>{{0,-1},{-1,0},{1,0},{0,1}}) {
            game::Vector2 p{goal.x+d.x*radius,goal.y+d.y*radius};
            if(ResidentWalkable(residents[i].map,p)) return p;
        }
    return ResidentPorch(i);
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
    if ((tutorialStage<8 && tutorialPage>=0) || !g_PlayerActor.IsActive() || LifeModal() || QuestModal() || journal ||
        helpOpen || confirmReset || confirmExit || pendingChoice >= 0)
    {
        return;
    }
    auto &routine = residentRoutines[i];
    const int phase = tutorialStage<8 ? 0 : ResidentPhase(i);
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
        if ((phase == 5 && routine.atHome) || routine.rest > 0)
        {
            return;
        }
        ++routine.visits;
    }
    if (changed || routine.next >= routine.route.size())
    {
        routine.destination = ResidentDestination(i, phase, routine.visits);
        routine.route = ResidentRoute(residents[i].map, actor.Position(), routine.destination, i);
        routine.next = 0;
        routine.rest = ResidentPause(i, phase, routine.visits);
    }
    float remaining = elapsed * residentMovement[i].speed;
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
        const float step = (std::min)(4.f,(std::min)(remaining, distance));
        const game::Vector2 next{current.x+dx/distance*step,current.y+dy/distance*step};
        const auto world=game::WorldPoint(residents[i].map,next);
        const auto before=actor.WorldPosition();
        if(PeopleBlockMove(i,before,world)) {
            routine.route=ResidentRoute(residents[i].map,current,routine.destination,i);
            routine.next=0;
            return;
        }
        if(game::TreeBlocks(world,10)) { routine.route.clear();routine.next=0;return; }
        // Final live-body check covers newly added solids as well as the route footprints.
        for(float x:{-10.f,0.f,10.f}) for(float y:{-10.f,0.f,10.f})
            if(g_Scene.BlockingAt({world.x+x,world.y+y})) {
                routine.route.clear(); routine.next=0; routine.rest=1; return;
            }
        actor.Position() = next;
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

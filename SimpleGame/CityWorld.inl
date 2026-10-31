// Included after the renderer helpers. World positions use ground-plane coordinates.
struct Resident
{
    int map;
    float x, y;
    const char *name;
    const char *task;
    const char *memory;
    const char *a;
    const char *b;
};

const char *districtNames[] = {"시계광장", "월영거리", "안개항", "백록언덕", "별빛골목"};
const Resident residents[] = {{0,
                               -160,
                               80,
                               "강도윤 / 전차 차장",
                               "도시락이 사라졌어. 찾는 김에 운행 기록도 부탁해!",
                               "출발을 알리는 종소리. 네가 떠난 뒤에도 누군가는 기다리고 있었다.",
                               "추억의 빈 좌석을 남긴다",
                               "이웃들의 짐을 싣는다"},
                              {0,
                               160,
                               80,
                               "윤서진 / 기자",
                               "주소가 사라졌다니, 기삿거리군요. 기록을 찾아 주세요.",
                               "이곳은 편지를 보내겠다고 약속했던 주소였다.",
                               "동의받은 이름을 공개한다",
                               "익명으로 기사화한다"},
                              {1,
                               -160,
                               80,
                               "한유리 / 다방 주인",
                               "신메뉴는 망했어요. 대신 축음기라도 살려 주세요.",
                               "이 창가에서 우리는 함께 떠날 여행을 꿈꿨다.",
                               "옛 약속의 곡을 튼다",
                               "유리가 고른 새 곡을 튼다"},
                              {1,
                               160,
                               80,
                               "백하린 / 배우",
                               "연습하다 결말을 잃어버렸어요. 대본 조각을 찾아 주세요.",
                               "우리는 같은 공연을 보고도 서로 다른 결말을 상상했다.",
                               "옛 결말을 복원한다",
                               "하린의 새 결말을 공연한다"},
                              {2,
                               -160,
                               80,
                               "오태오 / 밀수꾼",
                               "또 상자를 잘못 골랐군. 화물 기록 좀 찾아 줘.",
                               "나 역시 떠나는 이유를 끝내 설명하지 못했다.",
                               "개인 편지를 먼저 읽는다",
                               "이웃들의 기록부터 전달한다"},
                              {3,
                               -160,
                               80,
                               "정세연 / 기록 관리인",
                               "분류는 완벽합니다. 사라진 집들의 기록만 빼면요.",
                               "언덕 아래 불빛 하나하나는 누군가의 집이었다.",
                               "동의받은 원문을 전시한다",
                               "이름을 가리고 기록을 전시한다"},
                              {4,
                               -160,
                               80,
                               "문정임 / 수선공",
                               "하나 고치니 둘이 고장 나네. 마당 전등 부품 좀 구해 와.",
                               "고쳐 주신 장난감. 받은 친절은 언젠가 돌려주기로 했다.",
                               "옛 마당의 모습을 보존한다",
                               "함께 가져갈 전등을 만든다"}};

struct Progress
{
    int stage = 0, items = 0, choice = 0, action = 0;
}; // action: current choice's handover committed

Progress progress[7];
int district = 0, tracked = 0, level = 1, experience = 0, coins = 0, weapon = 0, ending = 0;
int pendingChoice = -1, memoryView = -1;
float health = 100, attackWait = 0, hurtWait = 0, skillWait = 0, clockTime = 18;
bool keys[256] = {}, journal = false, rain = true, postFx = true;
bool confirmReset = false;
bool helpOpen = false, confirmExit = false;
float enemyFlash[3] = {}, playerFlash = 0;
std::chrono::steady_clock::time_point lastSavedAt;
int tutorialStage = 0, tutorialPage = 0; // 8: finished; page -1: exploration
const float warpX[] = {-520, 520, 0, 0}, warpY[] = {0, 0, 390, -410};

game::Vector2 ActorPosition(const std::string &name, game::Vector2 fallback)
{
    const game::Actor *actor = g_Scene.Find(name);
    return actor ? actor->WorldPosition() : fallback;
}

bool ActorCanInteract(const std::string &name)
{
    const game::Actor *actor = g_Scene.Find(name);
    return actor ? actor->IsVisible() : !g_SceneInitialized;
}

// Player coordinates are the ground footpoint; bounds match the visible platform.
int StandingWarp()
{
    for (int i = 0; i < 4; ++i)
    {
        const std::string name = "warp-" + std::to_string(i);
        const auto p = ActorPosition(name, {warpX[i], warpY[i]});

        if (ActorCanInteract(name) && std::fabs(g_PlayerX - p.x) <= 23 &&
            std::fabs(g_PlayerY - p.y) <= 15)
        {
            return i;
        }
    }

    return -1;
}

float enemyHp[3] = {50, 50, 50}, respawn[3] = {};
const float enemyX[3] = {-360, 0, 360};
const float enemyY = -240;
const float itemX[3] = {-360, 0, 360};
const float itemY = -350;
char notice[256] = "돌아온 것을 환영합니다. 주민 곁에서 [스페이스]를 누르세요.";
void ClearQuestModal();
int TutorialPageCount(int stage);
bool WatchReturned();
std::wstring g_SaveDirectory = L".";

std::wstring SavePath(const wchar_t *name = L"last_light_quests3.txt")
{
    return g_SaveDirectory + L"/" + name;
}

int Completed()
{
    int n = 0;

    for (auto &p : progress)
    {
        if (p.stage == 3)
        {
            ++n;
        }
    }

    return n;
}

void Reward(int amount)
{
    experience += amount;
    while (experience >= level * 60)
    {
        experience -= level * 60;
        ++level;
        health = 100;
    }
}

bool SaveWorld(bool announce = false)
{
    const auto temporary = SavePath(L"last_light_quests3.tmp");
    std::ofstream f(temporary.c_str());
    f.imbue(std::locale::classic());

    if (!f)
    {
        sprintf_s(notice, "저장 실패: 임시 저장 파일을 열 수 없습니다.");

        return false;
    }

    f << "LASTLIGHT5\n"
      << district << ' ' << g_PlayerX << ' ' << g_PlayerY << ' ' << level << ' ' << experience
      << ' ' << coins << ' ' << weapon << ' ' << ending << ' ' << tracked << '\n';

    for (auto &p : progress)
    {
        f << p.stage << ' ' << p.items << ' ' << p.choice << ' ' << p.action << '\n';
    }

    f << tutorialStage << ' ' << tutorialPage << '\n';
    f.flush();
    bool written = !!f;
    f.close();

    if (!written || f.fail() ||
        !MoveFileExW(temporary.c_str(),
                     SavePath().c_str(),
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
    {
        sprintf_s(notice, "저장에 실패했습니다. 기존 저장 파일은 유지됩니다.");

        return false;
    }

    lastSavedAt = std::chrono::steady_clock::now();
    if (announce)
    {
        sprintf_s(notice, "진행 상황을 저장했습니다.");
    }
    return true;
}

void ResetWorld()
{
    if (GetFileAttributesW(SavePath().c_str()) != INVALID_FILE_ATTRIBUTES &&
        !CopyFileW(SavePath().c_str(), SavePath(L"last_light_quests3.backup.txt").c_str(), FALSE))
    {
        confirmReset = false;
        sprintf_s(notice, "기존 저장 백업에 실패하여 초기화를 취소했습니다.");

        return;
    }

    ClearQuestModal();

    for (auto &p : progress)
    {
        p = Progress{};
    }

    tutorialStage = 0;
    tutorialPage = 0;
    district = tracked = experience = coins = weapon = ending = 0;
    level = 1;
    g_PlayerX = g_PlayerY = 0;
    health = 100;
    clockTime = 18;
    attackWait = hurtWait = skillWait = 0;
    pendingChoice = memoryView = -1;
    journal = confirmReset = helpOpen = confirmExit = false;

    for (bool &key : keys)
    {
        key = false;
    }

    for (int i = 0; i < 3; ++i)
    {
        enemyHp[i] = 50;
        respawn[i] = 0;
    }

    g_WorldMonitor.ResetTracking("새 게임으로 진행 상황을 초기화했습니다.");
    ResetMonitorObservations();
    SaveWorld();
}

bool LoadWorld()
{
    std::ifstream f(SavePath().c_str());
    f.imbue(std::locale::classic());
    std::string tag;
    int m, l, xp, c, w, e, t;
    float x, y;
    Progress next[7];

    if (!(f >> tag) || (tag != "LASTLIGHT3" && tag != "LASTLIGHT4" && tag != "LASTLIGHT5") ||
        !(f >> m >> x >> y >> l >> xp >> c >> w >> e >> t))
    {
        sprintf_s(notice, "저장된 기록이 없습니다. 서우의 편지에서 이야기를 시작합니다.");

        return false;
    }

    for (auto &p : next)
    {
        if (!(f >> p.stage >> p.items >> p.choice) || p.stage < 0 || p.stage > 3 || p.items < 0 ||
            p.items > 32 || p.choice < 0 || p.choice > 2 || (p.stage == 3 && p.choice == 0))
        {
            sprintf_s(notice, "저장 데이터가 올바르지 않습니다.");

            return false;
        }

        if (tag == "LASTLIGHT5" && (!(f >> p.action) || p.action < 0 || p.action > 1))
        {
            sprintf_s(notice, "저장된 상호작용 상태가 올바르지 않습니다.");

            return false;
        }
    }

    const int counts[] = {3, 3, 2, 4, 4, 3, 7};

    for (int i = 0; i < 7; ++i)
    {
        if (next[i].items > counts[i] || (next[i].stage == 0 && next[i].items != 0) ||
            (next[i].stage == 1 && next[i].items >= counts[i]) ||
            (next[i].stage >= 2 && next[i].items != counts[i]))
        {
            sprintf_s(notice, "저장된 의뢰 단계가 올바르지 않습니다.");

            return false;
        }
    }

    if (m < 0 || m > 4 || l < 1 || l > 10000 || xp < 0 || xp >= l * 60 || c < 0 || w < 0 || w > 3 ||
        e < 0 || e > 2 || t < 0 || t > 6 || !std::isfinite(x) || !std::isfinite(y) ||
        std::fabs(x) > 570 || std::fabs(y) > 430)
    {
        sprintf_s(notice, "저장된 값이 올바르지 않습니다.");

        return false;
    }

    int ts = 8, tp = -1;
    const int pages[] = {5, 4, 4, 4, 4, 5, 0, 7, 0};

    if (tag != "LASTLIGHT3" && (!(f >> ts >> tp) || ts < 0 || ts > 8 || tp < -1 ||
                                tp >= (tag == "LASTLIGHT4" ? pages[ts] : TutorialPageCount(ts))))
    {
        sprintf_s(notice, "튜토리얼 저장 데이터가 올바르지 않습니다.");

        return false;
    }

    // Old dialogue page numbers changed after separating speakers. Resume the scene safely.
    if (tag == "LASTLIGHT4" && ts < 8)
    {
        tp = ts == 0 ? 0 : -1;
    }

    // Parsing must finish before changing a single live game or modal field.
    ClearQuestModal();
    journal = confirmReset = helpOpen = confirmExit = false;
    attackWait = hurtWait = skillWait = 0;

    tutorialStage = ts;
    tutorialPage = tp;

    for (bool &held : keys)
    {
        held = false;
    }

    district = m;
    g_PlayerX = x;
    g_PlayerY = y;
    level = l;
    experience = xp;
    coins = c;
    weapon = w;
    ending = e;
    tracked = t;

    for (int i = 0; i < 7; ++i)
    {
        progress[i] = next[i];
    }

    pendingChoice = memoryView = -1;
    health = 100;

    for (int i = 0; i < 3; ++i)
    {
        enemyHp[i] = 50;
        respawn[i] = 0;
    }

    g_WorldMonitor.ResetTracking(
        "저장 기록을 불러왔습니다. 사건 집계와 마을 관측을 새로 시작합니다.");
    ResetMonitorObservations();
    sprintf_s(notice, "불러왔습니다. 당신의 선택은 그대로 남아 있습니다.");
    return true;
}

void Travel(int next)
{
    RefreshMonitoring(true);
    const std::string description =
        std::string(districtNames[district]) + " → " + districtNames[next];
    district = next;
    g_WorldMonitor.Record(game::WorldEventType::Travel, next, description, "player");
    g_PlayerX = 0;
    g_PlayerY = 0;

    for (int i = 0; i < 3; ++i)
    {
        enemyHp[i] = 50;
        respawn[i] = 0;
    }

    sprintf_s(notice, "%s 도착. 의뢰 일지에서 목적지를 확인하세요.", districtNames[next]);
}

bool Near(float x, float y, float range = 65)
{
    return std::hypot(g_PlayerX - x, g_PlayerY - y) < range;
}

bool NearActor(const std::string &name, game::Vector2 fallback, float range = 65)
{
    const auto p = ActorPosition(name, fallback);
    return g_PlayerActor.IsActive() && ActorCanInteract(name) && Near(p.x, p.y, range);
}

#include "QuestFlow.inl"
#include "Tutorial.inl"

struct NavigationGoal
{
    int map = 0;
    game::Vector2 position;
    const char *label = "";
};

bool CurrentNavigation(NavigationGoal &goal)
{
    if (tutorialStage < 8)
    {
        if (tutorialPage >= 0)
        {
            return false;
        }
        goal.map = tutorialStage == 7 ? 1 : 0;
        goal.position = TutorialPosition();
        goal.label = tutorialGoals[tutorialStage];
    }
    else
    {
        if (progress[tracked].stage == 3)
        {
            return false;
        }
        const auto *step = CurrentStep(tracked);
        const int npc = step ? step->npc : tracked;
        goal.map = step ? step->map : residents[tracked].map;
        goal.position =
            npc >= 0 ? ActorPosition(residents[npc].name, {residents[npc].x, residents[npc].y})
                     : ActorPosition("quest-object-" + std::to_string(tracked), {step->x, step->y});
        goal.label = GoalText(tracked);
    }
    if (goal.map != district)
    {
        int station = 0;
        if (district == 0)
        {
            const int stations[] = {0, 0, 3, 2, 1};
            station = stations[goal.map];
        }
        else
        {
            float best = 100000;
            for (int i = 0; i < 4; ++i)
            {
                const float distance = std::hypot(g_PlayerX - warpX[i], g_PlayerY - warpY[i]);
                if (distance < best)
                {
                    best = distance;
                    station = i;
                }
            }
        }
        goal.position =
            ActorPosition("warp-" + std::to_string(station), {warpX[station], warpY[station]});
        goal.label =
            district == 0 ? "목적 지역으로 가는 파란 발판" : "시계광장으로 돌아가는 파란 발판";
    }
    return true;
}

void AttackWorld(bool skill)
{
    if (!g_PlayerActor.IsActive() || attackWait > 0 || (skill && (level < 2 || skillWait > 0)))
    {
        return;
    }

    attackWait = .35f;

    if (skill)
    {
        skillWait = 3;
    }

    for (int i = 0; i < 3; ++i)
    {
        if (enemyHp[i] > 0 &&
            NearActor("enemy-" + std::to_string(i), {enemyX[i], enemyY}, skill ? 200.0f : 105.0f))
        {
            enemyHp[i] -= (skill ? 40 : 22) + weapon * 12 + level * 2;
            enemyFlash[i] = .16f;

            if (enemyHp[i] <= 0)
            {
                respawn[i] = 30;
                g_WorldMonitor.Record(game::WorldEventType::MonsterDefeated,
                                      district,
                                      "플레이어가 약탈자를 격퇴했습니다.",
                                      "player",
                                      MonitorMonsterId(i));
                Reward(15);
                coins += 5;
                sprintf_s(notice, "약탈자 격퇴: 경험치 +15, 화폐 +5.");
            }
        }
    }
}

void TickWorld(float dt)
{
    attackWait -= dt;
    skillWait -= dt;
    hurtWait -= dt;
    playerFlash = (std::max)(0.f, playerFlash - dt);
    for (float &flash : enemyFlash)
    {
        flash = (std::max)(0.f, flash - dt);
    }
    clockTime += dt * .015f;

    if (clockTime >= 24)
    {
        clockTime -= 24;
    }

    if (!g_PlayerActor.IsActive() || (tutorialStage < 8 && tutorialPage >= 0) || QuestModal() ||
        confirmReset || confirmExit || helpOpen || memoryView >= 0 || pendingChoice >= 0 ||
        journal || (Completed() == 7 && ending == 0))
    {
        return;
    }

    float dx = (keys['d'] ? 1.f : 0) - (keys['a'] ? 1.f : 0),
          dy = (keys['w'] ? 1.f : 0) - (keys['s'] ? 1.f : 0);
    float len = std::hypot(dx, dy);

    if (len > 0)
    {
        const float nextX = (std::max)(-570.f, (std::min)(570.f, g_PlayerX + dx / len * 210 * dt));
        const float nextY = (std::max)(-430.f, (std::min)(430.f, g_PlayerY + dy / len * 210 * dt));
        // Resolve each axis from the previous position. Entering a building from
        // its north/side must not teleport the player to the south edge.
        if (!g_Scene.BlockingAt({nextX, g_PlayerY}))
        {
            g_PlayerX = nextX;
        }
        if (!g_Scene.BlockingAt({g_PlayerX, nextY}))
        {
            g_PlayerY = nextY;
        }
    }

    if (tutorialStage < 8)
    {
        return; // First chapter teaches exploration without combat pressure.
    }

    if (keys['j'])
    {
        AttackWorld(false);
    }

    for (int i = 0; i < 3; ++i)
    {
        if (enemyHp[i] <= 0)
        {
            respawn[i] -= dt;

            if (respawn[i] <= 0 &&
                !Near(ActorPosition("enemy-" + std::to_string(i), {enemyX[i], enemyY}).x,
                      ActorPosition("enemy-" + std::to_string(i), {enemyX[i], enemyY}).y,
                      130))
            {
                enemyHp[i] = 50 + district * 8;
                g_WorldMonitor.Record(game::WorldEventType::MonsterRespawned,
                                      district,
                                      "약탈자가 다시 나타났습니다.",
                                      MonitorMonsterId(i));
            }
        }
        else if (hurtWait <= 0 && NearActor("enemy-" + std::to_string(i), {enemyX[i], enemyY}, 45))
        {
            health -= 12;
            playerFlash = .22f;
            hurtWait = .8f;
        }
    }

    if (g_PlayerY > 0)
    {
        health = (std::min)(100.f, health + dt * 12);
    }

    if (health <= 0)
    {
        g_WorldMonitor.Record(game::WorldEventType::PlayerRescued,
                              district,
                              "쓰러진 플레이어를 주민이 구조했습니다.",
                              "player");
        health = 100;
        g_PlayerX = g_PlayerY = 0;
        sprintf_s(notice, "주민이 당신을 데려왔습니다. 쉬면서 장비를 정비하고 다시 도전하세요.");
    }
}

#include "PixelCity.inl"

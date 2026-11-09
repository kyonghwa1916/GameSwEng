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

const char *districtNames[] = {"마을마당", "생활거리", "들녘길", "과수언덕", "농가마당"};
const Resident residents[] = {
    {0,
     -160,
     80,
     "강도윤 / 이장",
     "공동밭은 새 이웃이 감당할 만큼만 나누면 됩니다.",
     "예전 직장에서는 모른다는 말을 미뤘다. 이곳에서는 함께 물어보는 법을 배운다.",
     game::ResidentDefinitions()[0].choiceA,
     game::ResidentDefinitions()[0].choiceB},
    {0,
     160,
     80,
     "윤서진 / 종묘점",
     "모르는 것은 질문해 주세요. 실패한 관찰도 기록이 됩니다.",
     "모든 답을 빨리 내놓지 않아도, 함께 관찰한 하루는 남는다.",
     game::ResidentDefinitions()[1].choiceA,
     game::ResidentDefinitions()[1].choiceB},
    {1,
     -160,
     80,
     "한유리 / 마을상회",
     "조금 나온 수확도 놓을 수 있는 진열대를 만들어요.",
     "상자에 남은 이름을 보며, 돌아간 이웃도 여기서 한때 살았음을 떠올린다.",
     game::ResidentDefinitions()[2].choiceA,
     game::ResidentDefinitions()[2].choiceB},
    {1,
     160,
     80,
     "백하린 / 공동부엌",
     "완벽한 한 끼보다 편하게 앉을 의자가 먼저예요.",
     "빈 의자를 남겨 두는 일은, 누군가에게 꼭 오라고 강요하지 않는 초대였다.",
     game::ResidentDefinitions()[3].choiceA,
     game::ResidentDefinitions()[3].choiceB},
    {2,
     -160,
     80,
     "오태오 / 장비 관리",
     "빌린 도구는 다음 사람이 쓸 수 있게 돌려주세요.",
     "회사에서 쓰던 체크리스트가 이웃에게 도구를 돌려주는 메모가 되었다.",
     game::ResidentDefinitions()[4].choiceA,
     game::ResidentDefinitions()[4].choiceB},
    {3,
     -160,
     80,
     "정세연 / 과수원",
     "열매가 적게 달린 날도 나무의 한 해에 들어갑니다.",
     "나무의 그늘은 누가 먼저 심었는지 묻지 않고 다음 사람에게 이어진다.",
     game::ResidentDefinitions()[5].choiceA,
     game::ResidentDefinitions()[5].choiceB},
    {4,
     -160,
     80,
     "문정임 / 공동텃밭",
     "오늘은 잘한 일 없어도 괜찮지. 꽃 본 것도 하루 한 일인데.",
     "누군가에게 필요한 사람이 되어야만 하루를 잘 산 것은 아니었다.",
     game::ResidentDefinitions()[6].choiceA,
     game::ResidentDefinitions()[6].choiceB}};

struct Progress
{
    int stage = 0, items = 0, choice = 0, action = 0;
}; // action: current choice's handover committed

Progress progress[7];
int district = 0, tracked = 0, level = 1, experience = 0, coins = 0, weapon = 0, ending = 0;
int pendingChoice = -1, memoryView = -1;
float health = 100, attackWait = 0, hurtWait = 0, skillWait = 0, clockTime = 8;
bool keys[256] = {}, journal = false, rain = true, postFx = true;
bool confirmReset = false;
bool helpOpen = false, confirmExit = false;
bool lifeJournalOpen = false, nextCharacterPrompt = false;
int socialNpc = -1, lifeJournalTab = 0, lifeTimeScale = 1;
bool npcWalking[7] = {};
void ResetResidentRoutines();
bool TryResidentHome();
std::uint64_t lastPublishedLifeMemory = 0;
float enemyFlash[3] = {}, playerFlash = 0;
std::chrono::steady_clock::time_point lastSavedAt;
int tutorialStage = 0, tutorialPage = 0; // 8: finished; page -1: exploration
const float warpX[] = {-520, 520, 0, 0}, warpY[] = {0, 0, 390, -410};

const char *ResidentDisplayName(int index)
{
    static std::array<std::string, game::ResidentCount> names;
    static int lastYear = -1;
    if (lastYear != g_Life.year)
    {
        for (int i = 0; i < game::ResidentCount; ++i)
        {
            names[i] = g_Life.ResidentName(i) + " / " + game::ResidentDefinitions()[i].role;
        }
        lastYear = g_Life.year;
    }
    return names.at(index).c_str();
}

bool LifeModal()
{
    return socialNpc >= 0 || lifeJournalOpen || nextCharacterPrompt || g_Life.callPending;
}

std::string CurrentStoryText(const char *text)
{
    std::string result = text ? text : "";
    for (int i = 0; i < 7; ++i)
    {
        if (g_Life.residents[i].generation == 0)
        {
            continue;
        }
        const auto &definition = game::ResidentDefinitions()[i];
        const std::string oldName = definition.name;
        const std::string newName = definition.successor;
        for (int shortened = 0; shortened < 2; ++shortened)
        {
            const auto oldPart = shortened ? oldName.substr(3) : oldName;
            const auto newPart = shortened ? newName.substr(3) : newName;
            std::size_t at = 0;
            while ((at = result.find(oldPart, at)) != std::string::npos)
            {
                result.replace(at, oldPart.size(), newPart);
                at += newPart.size();
            }
        }
    }
    return result;
}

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
char notice[256] = "한 달의 이웃에 오신 것을 환영합니다. 오늘은 이름부터 나누어 보세요.";
void ClearQuestModal();
int TutorialPageCount(int stage);
bool WatchReturned();
std::wstring g_SaveDirectory = L".";

std::wstring SavePath(const wchar_t *name = L"one_month_world.txt")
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
    FlushLifeMemories();
    const auto temporary = SavePath(L"one_month_world.tmp");
    std::ofstream f(temporary.c_str());
    f.imbue(std::locale::classic());

    if (!f)
    {
        sprintf_s(notice, "저장 실패: 임시 저장 파일을 열 수 없습니다.");

        return false;
    }

    f << "ONEMONTH1\n"
      << district << ' ' << g_PlayerX << ' ' << g_PlayerY << ' ' << level << ' ' << experience
      << ' ' << coins << ' ' << weapon << ' ' << ending << ' ' << tracked << '\n';

    for (auto &p : progress)
    {
        f << p.stage << ' ' << p.items << ' ' << p.choice << ' ' << p.action << '\n';
    }

    f << tutorialStage << ' ' << tutorialPage << '\n';
    g_Life.Write(f);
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
        !CopyFileW(SavePath().c_str(), SavePath(L"one_month_world.backup.txt").c_str(), FALSE))
    {
        confirmReset = false;
        sprintf_s(notice, "기존 저장 백업에 실패하여 초기화를 취소했습니다.");

        return;
    }

    ClearQuestModal();
    g_Life = game::LifeSimulation{};
    lastPublishedLifeMemory = 0;
    lifeJournalOpen = nextCharacterPrompt = false;
    socialNpc = -1;
    lifeTimeScale = 1;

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
    clockTime = 8;
    ResetResidentRoutines();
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
    f.seekg(0, std::ios::end);
    const auto saveBytes = f.tellg();
    if (saveBytes > std::streamoff(4 * 1024 * 1024))
    {
        sprintf_s(notice, "저장 파일이 허용 크기를 초과했습니다. 현재 상태를 유지합니다.");
        return false;
    }
    f.seekg(0);
    std::string tag;
    int m, l, xp, c, w, e, t;
    float x, y;
    Progress next[7];

    if (!(f >> tag) || tag != "ONEMONTH1" || !(f >> m >> x >> y >> l >> xp >> c >> w >> e >> t))
    {
        sprintf_s(notice, "한 달 살기를 시작합니다. 이전 이야기의 저장은 별도 파일로 보존됩니다.");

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

        if (!(f >> p.action) || p.action < 0 || p.action > 1)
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
    if (!(f >> ts >> tp) || ts < 0 || ts > 8 || tp < -1 || tp >= TutorialPageCount(ts))
    {
        sprintf_s(notice, "튜토리얼 저장 데이터가 올바르지 않습니다.");

        return false;
    }

    game::LifeSimulation nextLife;
    if (!nextLife.Read(f))
    {
        sprintf_s(notice, "생활·관계·생애 기록을 읽을 수 없습니다. 현재 상태는 유지합니다.");
        return false;
    }
    std::string trailing;
    if (f >> trailing)
    {
        sprintf_s(notice, "저장 끝에 알 수 없는 데이터가 있습니다. 현재 상태는 유지합니다.");
        return false;
    }
    for (int i = 0; i < 7; ++i)
    {
        if (nextLife.choices[i] != next[i].choice)
        {
            sprintf_s(notice, "의뢰 선택과 생애 기록이 일치하지 않습니다.");
            return false;
        }
    }

    // Parsing must finish before changing a single live game or modal field.
    ClearQuestModal();
    g_Life = std::move(nextLife);
    lastPublishedLifeMemory = g_Life.memorySequence;
    socialNpc = -1;
    lifeJournalOpen = nextCharacterPrompt = false;
    lifeTimeScale = 1;
    clockTime = 8 + static_cast<float>(g_Life.daySeconds / game::SecondsPerLifeDay) * 16;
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
    ResetResidentRoutines();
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
#include "LifeGameplay.inl"
#include "ResidentRoutines.inl"

struct NavigationGoal
{
    int map = 0;
    game::Vector2 position;
    const char *label = "";
};

bool CurrentNavigation(NavigationGoal &goal)
{
    if (LifeModal())
    {
        return false;
    }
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
    else if (progress[tracked].stage == 0 &&
             ((g_Life.plantedDay < 0 && g_Life.harvests == 0) ||
              (g_Life.plantedDay >= 0 &&
               (g_Life.wateredDay != g_Life.day ||
                (g_Life.day - g_Life.plantedDay >= 3 && g_Life.waterings >= 2)))))
    {
        goal.map = 0;
        goal.position = kLifeFarm;
        goal.label = "마을마당의 작은 텃밭 돌보기";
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
    if (!g_PlayerActor.IsActive() || (tutorialStage < 8 && tutorialPage >= 0) || QuestModal() ||
        confirmReset || confirmExit || helpOpen || LifeModal() || memoryView >= 0 ||
        pendingChoice >= 0 || journal)
    {
        return;
    }

    if (tutorialStage >= 8)
    {
        TickLife(g_LifeFrameSeconds >= 0 ? g_LifeFrameSeconds : dt);
        if (LifeModal())
        {
            return;
        }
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
}

#include "PixelCity.inl"

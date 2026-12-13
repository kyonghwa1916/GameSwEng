// Included after the renderer helpers. World positions use ground-plane coordinates.
struct Resident
{
    int map;
    float x, y;
    const char *name;
    const char *task;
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
     game::ResidentDefinitions()[0].choiceA,
     game::ResidentDefinitions()[0].choiceB},
    {0,
     160,
     80,
     "윤서진 / 종묘점",
     "모르는 것은 질문해 주세요. 실패한 관찰도 기록이 됩니다.",
     game::ResidentDefinitions()[1].choiceA,
     game::ResidentDefinitions()[1].choiceB},
    {1,
     -160,
     80,
     "한유리 / 마을상회",
     "조금 나온 수확도 놓을 수 있는 진열대를 만들어요.",
     game::ResidentDefinitions()[2].choiceA,
     game::ResidentDefinitions()[2].choiceB},
    {1,
     160,
     80,
     "백하린 / 공동부엌",
     "완벽한 한 끼보다 편하게 앉을 의자가 먼저예요.",
     game::ResidentDefinitions()[3].choiceA,
     game::ResidentDefinitions()[3].choiceB},
    {2,
     -160,
     80,
     "오태오 / 장비 관리",
     "빌린 도구는 다음 사람이 쓸 수 있게 돌려주세요.",
     game::ResidentDefinitions()[4].choiceA,
     game::ResidentDefinitions()[4].choiceB},
    {3,
     -160,
     80,
     "정세연 / 과수원",
     "열매가 적게 달린 날도 나무의 한 해에 들어갑니다.",
     game::ResidentDefinitions()[5].choiceA,
     game::ResidentDefinitions()[5].choiceB},
    {4,
     -160,
     80,
     "문정임 / 공동텃밭",
     "오늘은 잘한 일 없어도 괜찮지. 꽃 본 것도 하루 한 일인데.",
     game::ResidentDefinitions()[6].choiceA,
     game::ResidentDefinitions()[6].choiceB}};

struct Progress
{
    int stage = 0, items = 0, choice = 0, action = 0;
}; // action: current choice's handover committed

Progress progress[7];
game::HomeEconomy homeEconomy;
int shopOpen=-1;
bool BuyShopItem(int slot);
int district = 0, tracked = 0, level = 1, experience = 0, coins = 0, weapon = 0, ending = 0;
int pendingChoice = -1;
float health = 100, attackWait = 0, hurtWait = 0, skillWait = 0, clockTime = 8;
bool keys[256] = {}, journal = false, rain = true, postFx = true;
bool playerWalking = false;
float playerHeading = 0, playerWalkPhase = 0;
bool confirmReset = false;
bool helpOpen = false, confirmExit = false;
bool demoMenuOpen=false, demoActive=false;
bool titleOpen=false,titleHasSave=false,titleConfirmNew=false,demoFromTitle=false;
int titleSelection=0;
bool keepPrompts=true, titleSettings=false;
std::wstring demoOriginalDirectory;
bool lifeJournalOpen = false, nextCharacterPrompt = false;
int socialNpc = -1, lifeJournalTab = 0, lifeTimeScale = 1;
constexpr int kitchenResident = 3;
int greetingResident = -1;
const char *greetingLine = "";
const char *const requestGreeting[][2]={
    {"그날 한 고랑만 맡겠다고 하셨지요. 저 끝 말뚝까지가 그 고랑입니다. 오늘도 거기까지만 합시다.",
     "같이 맡기로 한 고랑, 오늘은 제가 물을 댔습니다. 다음번엔 물꼬 여는 법도 같이 보시지요."},
    {"써 주신 재배 메모, 첫 줄만 읽고도 모종을 살피러 가시더라고요. 짧게 쓰자는 말씀이 맞았어요.",
     "같이 그린 잎 그림 기억하세요? 오늘은 모종 옆에 대 보고, 어제보다 잎이 얼마나 폈는지 그려 봤어요."},
    {"우리 그 빈 상자, 진열대에 두길 잘했어요. 여기 무 두 알도 놓을까요? 두 알이면 어때요, 딱 좋지.",
     "그때 상자를 사이에 두고 직접 건네자고 했잖아요. 무 한 알 건네는 사이에 국 끓이는 법까지 배웠지 뭐예요."},
    {"같이 켠 식탁 등불, 약속한 날엔 조금 일찍 켜 둬요. 먼저 온 사람이 혼자 기다리는 기분은 안 들게요.",
     "편할 때 오시라고 비워 둔 그 의자요. 늦게 온 이웃이 거기 앉아서 국 한 그릇 비우고 갔어요."},
    {"그때 점검 메모부터 읽으셨죠. 오늘도 손잡이를 먼저 흔들어 봤습니다. 나사 하나 조이니 딱 잡히더군요.",
     "도구부터 돌려주자던 거, 잘하셨습니다. 정임 씨가 반납 날짜를 적어 둬서 다음 사람이 바로 찾아갔어요."},
    {"그늘 지도에 이름을 남기기 전에 정임 씨께 여쭤봤지요. 그분이 들려주신 얘기까지만 나무 옆에 적었어요.",
     "그늘 지도에는 돌본 방법부터 적기로 했지요. 물을 준 날 옆에, 잎이 다시 선 날도 작게 써 뒀어요."},
    {"우리 고친 등, 마당에 두길 잘했지? 해 지고도 꽃빛이 보여. 바쁜 일 없으면 조금 앉았다 가.",
     "우리 고친 등 빌려 가라 했잖아. 너도 골목 끝까지 갈 땐 들고 가. 다 쓴 다음에야 천천히 돌려주면 되지."}
};
const char *SupperGreeting(int dish)
{
    return dish == 1 ? "아, 여기 계셨네요. 같이 끓인 단호박죽, 설탕 한 숟갈 없이도 달았죠? 또 호박이 나면 저부터 불러 주세요."
                     : "저기요, 같이 먹은 뭇국 말이에요. 무가 달큰해서 국물까지 다 마셨잖아요. 다음엔 제가 썰 테니 옆에서 간 좀 봐 주세요.";
}
bool npcWalking[7] = {};
void ResetResidentRoutines();
bool TryResidentHome();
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

#include "MonthStory.inl"

bool LifeModal()
{
    return titleOpen || demoMenuOpen || InvitationOffered() || shopOpen>=0 || socialNpc >= 0 || greetingResident>=0 || lifeJournalOpen || nextCharacterPrompt || g_Life.callPending;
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
void ResetEnvironment();
game::Vector2 PersistentPlayerPosition();
int TutorialPageCount(int stage);
int LegacyTutorialPageCount(int stage);
int MigrateTutorialPage(int stage, int page);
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
    PublishLifeEvents();
    const auto temporary = SavePath(L"one_month_world.tmp");
    std::ofstream f(temporary.c_str());
    f.imbue(std::locale::classic());

    if (!f)
    {
        sprintf_s(notice, "저장 실패: 임시 저장 파일을 열 수 없습니다.");

        return false;
    }

    f << "ONEMONTH3\n"
      << district << ' ' << PersistentPlayerPosition().x << ' ' << PersistentPlayerPosition().y << ' ' << level << ' ' << experience
      << ' ' << coins << ' ' << weapon << ' ' << ending << ' ' << tracked << '\n';

    for (auto &p : progress)
    {
        f << p.stage << ' ' << p.items << ' ' << p.choice << ' ' << p.action << '\n';
    }

    f << tutorialStage << ' ' << tutorialPage << '\n';
    g_Life.Write(f);
    homeEconomy.Write(f);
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

bool ResetWorld()
{
    if (GetFileAttributesW(SavePath().c_str()) != INVALID_FILE_ATTRIBUTES &&
        !CopyFileW(SavePath().c_str(), SavePath(L"one_month_world.backup.txt").c_str(), FALSE))
    {
        confirmReset = false;
        sprintf_s(notice, "기존 저장 백업에 실패하여 초기화를 취소했습니다.");

        return false;
    }

    ClearQuestModal();
    g_Life = game::LifeSimulation{};
    homeEconomy=game::HomeEconomy{};
    shopOpen=-1;
    ResetEnvironment();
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
    ResetEnvironment();
    pendingChoice = -1;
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
    return SaveWorld();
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

    if (!(f >> tag) || (tag != "ONEMONTH1" && tag != "ONEMONTH2" && tag != "ONEMONTH3") ||
        !(f >> m >> x >> y >> l >> xp >> c >> w >> e >> t))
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
        (tag == "ONEMONTH1" ? (std::fabs(x) > 570 || std::fabs(y) > 430)
                            : !game::InsideWorld({x, y})))
    {
        sprintf_s(notice, "저장된 값이 올바르지 않습니다.");

        return false;
    }

    int ts = 8, tp = -1;
    if (!(f >> ts >> tp) || ts < 0 || ts > 8 || tp < -1 || tp >= (tag=="ONEMONTH3" ? TutorialPageCount(ts) : LegacyTutorialPageCount(ts)))
    {
        sprintf_s(notice, "튜토리얼 저장 데이터가 올바르지 않습니다.");

        return false;
    }

    if(tag!="ONEMONTH3") tp=MigrateTutorialPage(ts,tp);
    game::LifeSimulation nextLife;
    if (!nextLife.Read(f))
    {
        sprintf_s(notice, "생활·관계·생애 기록을 읽을 수 없습니다. 현재 상태는 유지합니다.");
        return false;
    }
    game::HomeEconomy nextEconomy;
    std::string trailing;
    if(f>>trailing) {
        if(trailing!="ECONOMY1" || !nextEconomy.Read(f) || (f>>trailing)) {
            sprintf_s(notice,"집·구매 저장 데이터가 올바르지 않습니다.");return false;
        }
    }
    for(int i=0;i<7;++i) {
        auto &memory=nextEconomy.requestMemories[i];
        if(!nextEconomy.hasRequestHistory && next[i].stage==3 && nextLife.residents[i].generation==0)
            memory={0,false};
        if(memory.generation>=0 && next[i].stage!=3) {
            sprintf_s(notice,"부탁과 주민의 기억이 서로 맞지 않습니다.");return false;
        }
    }
    if(nextLife.plantedDay>=0 && nextEconomy.plantedCrop<0) nextEconomy.plantedCrop=0;
    if(nextLife.plantedDay<0) nextEconomy.plantedCrop=-1;
    for (int i = 0; i < 7; ++i)
    {
        if (nextLife.choices[i] != next[i].choice)
        {
            sprintf_s(notice, "의뢰 선택과 생애 기록이 일치하지 않습니다.");
            return false;
        }
    }

    // Parsing must finish before changing a single live game or modal field.
    if (tag == "ONEMONTH1")
    {
        const auto migrated = game::WorldPoint(m, {x, y});
        x = migrated.x;
        y = migrated.y;
    }
    m = game::NeighborhoodAt({x, y});
    ClearQuestModal();
    g_Life = std::move(nextLife);
    homeEconomy=nextEconomy;
    shopOpen=-1;
    socialNpc = -1;
    lifeJournalOpen = nextCharacterPrompt = false;
    lifeTimeScale = 1;
    clockTime = std::fmod(8 + static_cast<float>(g_Life.daySeconds / game::SecondsPerLifeDay) * 24, 24.f);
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

    ResetEnvironment();
    pendingChoice = -1;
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

bool Near(float x, float y, float range = 65)
{
    return std::hypot(g_PlayerX - x, g_PlayerY - y) < range;
}

bool NearActor(const std::string &name, game::Vector2 fallback, float range = 65)
{
    const auto p = ActorPosition(name, fallback);
    return g_PlayerActor.IsActive() && ActorCanInteract(name) && Near(p.x, p.y, range);
}

struct BenchSpot { int map; game::Vector2 point; };
const BenchSpot benches[] = {{0,{95,-90}}, {1,{265,105}}, {2,{-220,105}}, {3,{270,105}},
    {1,{400,800}},{1,{400,-800}},{4,{-400,800}},{4,{-400,-800}}};

#include "QuestFlow.inl"
#include "Tutorial.inl"
#include "LifeGameplay.inl"
#include "ResidentRoutines.inl"
#include "EnvironmentGameplay.inl"
#include "PresentationMode.inl"

unsigned LifeGuideMask() {
    unsigned mask=homeEconomy.guideSteps;
    if(tutorialStage>=8 || g_Life.totalContacts>0) mask|=2;
    if(homeEconomy.furniture) mask|=8;
    if(g_Life.plantedDay>=0 || g_Life.harvests>0) mask|=32;
    return mask;
}
const char *lifeGuideTitles[]={"마을 길 걸어 보기","이웃과 첫 대화","종묘점에서 씨앗 구매",
                              "상회에서 가구 구매","내 집에 들어가기","내 밭에 씨앗 심기"};
const char *lifeGuideDetails[]={"방향키 / WASD로 이동","가까이에서 E / Space",
                               "마을마당 · 무 씨앗 3개 6화폐","서쪽 생활거리 · 가구 10화폐부터",
                               "마을마당 동쪽 · 문 앞 Space","집 앞 밭 · Space로 매일 돌보기"};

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
    else if (homeEconomy.month.host>=0 && VisitAvailable(homeEconomy.month.host))
    {
        const int host=homeEconomy.month.host;
        goal.map=residents[host].map;
        goal.position=ActorPosition(residents[host].name,{residents[host].x,residents[host].y});
        goal.label=visitScenes[host].action;
    }
    else if (homeEconomy.MealReady(g_Life.day))
    {
        goal.map = 1;
        goal.position = interiorMap == 1 ? RoomPoint(1, {-295, 256.5f}) : game::WorldPoint(1, {-277.5f, 125});
        goal.label = interiorMap == 1 ? "식탁에서 이웃과 식사하기" : "생활거리 서쪽 공동부엌으로";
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
    return true;
}

const char *ClockPauseReason()
{
    if(!g_PlayerActor.IsActive()) return "플레이어 비활성";
    if(titleOpen) return "타이틀 화면";
    if(demoMenuOpen) return "시연 메뉴";
    if(confirmReset || confirmExit) return "확인창";
    if(helpOpen) return "도움말";
    if(InvitationOffered()) return "이웃의 초대";
    if(greetingResident>=0) return "이웃의 인사";
    if(shopOpen>=0) return "구매 메뉴";
    if(journal || lifeJournalOpen) return "일지";
    if(g_Life.callPending) return "결과 전화";
    if(nextCharacterPrompt) return "다음 체류자 선택";
    if((tutorialStage<8 && tutorialPage>=0) || QuestModal() || socialNpc>=0 || pendingChoice>=0) return "대화";
    if(g_Life.outcome==game::StayOutcome::Returned || g_Life.outcome==game::StayOutcome::Deceased)
        return "체류 종료 · N으로 다음 인물";
    return nullptr;
}

bool TryRememberedGreeting()
{
    if(tutorialStage<8) return false;
    int nearest=-1;
    float best=68;
    bool changed=false;
    for(int i=0;i<7;++i) {
        auto &memory=homeEconomy.requestMemories[i];
        const int generation=g_Life.residents[i].generation;
        const bool supper=i==kitchenResident && homeEconomy.rememberedDish>=0 &&
                          homeEconomy.cookGeneration==generation;
        if(!supper && memory.generation!=generation) continue;
        const auto pos=ActorPosition(residents[i].name,{residents[i].x,residents[i].y});
        const bool outdoors=interiorMap<0 && residents[i].map==district;
        const float distance=std::hypot(g_PlayerX-pos.x,g_PlayerY-pos.y);
        if(memory.generation==generation && !memory.departed && (!outdoors || distance>110)) {
            memory.departed=true;
            changed=true;
        }
        if(outdoors && distance<best && (supper || memory.departed) &&
           !residentRoutines[i].atHome && ActorCanInteract(residents[i].name)) {
            nearest=i;
            best=distance;
        }
    }
    if(nearest<0) {
        if(changed) SaveWorld();
        return false;
    }
    greetingResident=nearest;
    auto &memory=homeEconomy.requestMemories[nearest];
    if(nearest==kitchenResident && homeEconomy.rememberedDish>=0 &&
       homeEconomy.cookGeneration==g_Life.residents[nearest].generation) {
        greetingLine=SupperGreeting(homeEconomy.rememberedDish);
        homeEconomy.ForgetSupper();
        memory.departed=false;
    } else {
        greetingLine=requestGreeting[nearest][progress[nearest].choice-1];
        memory={};
    }
    std::fill(std::begin(keys),std::end(keys),false);
    g_Audio.Play(game::SoundCue::Greeting);
    g_WorldMonitor.Record(game::WorldEventType::Relationship,district,greetingLine,
                          g_Life.PersonId(nearest),"character-"+std::to_string(g_Life.activeId));
    SaveWorld();
    RefreshMonitoring(true);
    return true;
}

void TickWorld(float dt)
{
    if(dt<=0) return; // Render/input synchronization must not consume active time twice.
    playerWalking = false;
    TickEnvironment(dt);
    g_Audio.Update(dt,clockTime<6 || clockTime>=18,ClockPauseReason()!=nullptr);
    attackWait -= dt;
    skillWait -= dt;
    hurtWait -= dt;
    playerFlash = (std::max)(0.f, playerFlash - dt);
    for (float &flash : enemyFlash)
    {
        flash = (std::max)(0.f, flash - dt);
    }
    if(ClockPauseReason()) return;
    // Exploration, including the introduction, uses the one existing life clock.
    TickLife(g_LifeFrameSeconds >= 0 ? g_LifeFrameSeconds : dt);
    if(ClockPauseReason()) return;

    if (seatedBench >= 0 || seatBlend > 0) return;
    if(OfferMidmonthVisit()) {
        std::fill(std::begin(keys),std::end(keys),false);
        g_Audio.Play(game::SoundCue::Greeting);
        SaveWorld();RefreshMonitoring(true);return;
    }
    if(TryRememberedGreeting()) return;
    float dx = (keys['d'] ? 1.f : 0) - (keys['a'] ? 1.f : 0),
          dy = (keys['w'] ? 1.f : 0) - (keys['s'] ? 1.f : 0);
    float len = std::hypot(dx, dy);

    if (len > 0)
    {
        const game::Vector2 beforeMove{g_PlayerX,g_PlayerY};
        const int steps=static_cast<int>(210*dt/4)+1;
        for(int step=0;step<steps;++step)
        {
            const float nextX=(std::max)(-game::WorldLimitX,(std::min)(game::WorldLimitX,g_PlayerX+dx/len*210*dt/steps));
            const float nextY=(std::max)(-game::WorldLimitY,(std::min)(game::WorldLimitY,g_PlayerY+dy/len*210*dt/steps));
            if(!BodyBlocked({nextX,g_PlayerY})) g_PlayerX=nextX;
            if(!BodyBlocked({g_PlayerX,nextY})) g_PlayerY=nextY;
        }
        const int neighborhood = game::NeighborhoodAt({g_PlayerX, g_PlayerY});
        const float movedX = g_PlayerX - beforeMove.x, movedY = g_PlayerY - beforeMove.y;
        const float distance = std::hypot(movedX, movedY);
        if (distance > 0) {
            playerWalking = true;
            playerHeading = std::atan2(movedX, -movedY);
            playerWalkPhase = std::fmod(playerWalkPhase + distance / 21.f, 6.2831853f);
        }
        if(distance>.01f) homeEconomy.guideSteps|=1;
        if (neighborhood != district)
        {
            district = neighborhood;
            g_WorldMonitor.Record(game::WorldEventType::Travel,
                                  district,
                                  std::string("길을 따라 ") + districtNames[district] +
                                      "에 들어왔습니다.",
                                  "player");
        }
    }
}

#include "PixelCity.inl"

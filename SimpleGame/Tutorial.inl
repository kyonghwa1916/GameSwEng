// Chapter one is a guided story, separate from optional character endings.
enum class StoryTone
{
    Dialogue,
    Guide,
    Narration,
    Memory
};

struct StoryLine
{
    const char *speaker;
    const char *first;
    const char *second;
    StoryTone tone;
};

const std::vector<StoryLine> tutorialScenes[] = {
    {{"한 달의 이웃 · 첫날",
      "퇴직하던 날, 책상 위 달력만 끝까지 치우지 못했다.",
      "이제 출근할 곳이 없다는 사실보다, 누구에게 안부를 물어야 할지가 낯설었다.",
      StoryTone::Narration},
     {"체험살이 안내장",
      "푸른들에서 한 달을 살아 보세요. 잘하는 일보다 함께한 하루를 기록합니다.",
      "기본 집과 식사는 준비되어 있습니다. 돌아가도, 남아도 괜찮습니다.",
      StoryTone::Guide},
     {"나",
      "짐은 작은 가방 하나였다. 예전 명함은 굳이 꺼내지 않았다.",
      "이곳에서는 무슨 일을 했던 사람보다, 오늘 어떤 이웃인지로 기억되고 싶었다.",
      StoryTone::Dialogue},
     {"나",
      "내가 없는 동안 이전 생활이 사라지는 것은 아닐 것이다.",
      "여기서의 한 달도, 언젠가 다음 사람에게 작은 기록으로 남겠지.",
      StoryTone::Memory},
     {"첫 인사",
      "방향키 또는 W·A·S·D로 걸을 수 있습니다.",
      "금빛 회관 표식에 다가가 스페이스를 누르세요. 대화도 같은 키로 넘깁니다.",
      StoryTone::Guide}},
    {{"마을마당",
      "회관 앞에는 누구의 글씨인지 다른 작업 메모가 나란히 붙어 있었다.",
      "빈칸에는 '새 이웃이 감당할 만큼'이라는 문장이 적혀 있었다.",
      StoryTone::Narration},
     {"나", "한 달 살기를 신청한 사람입니다. 어디부터 시작하면 좋을까요?", "", StoryTone::Dialogue},
     {"장면", "이장이 앞서 걷다가 멈추고 내 보폭에 맞춰 돌아왔다.", "", StoryTone::Narration},
     {"강도윤",
      "농사는 오래 했지. 그렇다고 오늘 날씨까지 내가 다 아는 건 아니고.",
      "처음부터 다 하려고 하지 말아요. 오늘은 공동밭 일지 한 장이면 됩니다.",
      StoryTone::Dialogue},
     {"안내",
      "마당 왼쪽의 강도윤에게 다가가 스페이스를 누르세요.",
      "관계는 큰 사건보다 짧은 안부와 실제로 지킨 약속에서 자랍니다.",
      StoryTone::Guide}},
    {{"강도윤",
      "공동밭 일지를 정리하려는데, 물 주는 시간을 적어 둔 장이 없어요.",
      "종묘점 서진 씨가 어제 밭을 봤으니 먼저 물어봐 줄래요?",
      StoryTone::Dialogue},
     {"나",
      "도와드리고 싶지만, 한 고랑도 제대로 돌볼 수 있을지 모르겠네요.",
      "",
      StoryTone::Dialogue},
     {"강도윤",
      "그 말부터 해 줘서 고맙지. 할 수 있는 만큼 알려 주는 게 가장 도움이 돼요.",
      "오늘은 일지를 찾아 서로 이름을 아는 것까지만 합시다.",
      StoryTone::Dialogue},
     {"장면",
      "예전 직장에서는 모른다는 말을 맨 마지막에 했다.",
      "여기서는 그 말이 일을 시작하는 방법일 수도 있겠다는 생각이 들었다.",
      StoryTone::Memory},
     {"작은 부탁 · 공동밭의 첫 줄",
      "관련 물건: 공동밭 일지 — 아직 찾지 못했습니다.",
      "목표: 마당 오른쪽 윤서진에게 어제 밭 상태를 물어보세요.",
      StoryTone::Guide}},
    {{"윤서진", "씨앗마다 설명할 것이 많은데… 오늘은 한 봉투만 고를까요?", "", StoryTone::Dialogue},
     {"나",
      "이장님이 공동밭 일지를 찾고 계세요. 물 주는 시간도 궁금하고요.",
      "",
      StoryTone::Dialogue},
     {"윤서진",
      "잎만 보지 말고 흙을 만져 보세요. 겉이 말라도 아래는 젖어 있을 수 있어요.",
      "제가 읽던 일지는 가판대 옆 벤치에 두었어요. 표찰 사이를 살펴보세요.",
      StoryTone::Dialogue},
     {"나", "정답을 외우기보다, 오늘 상태를 보고 적는 거군요.", "", StoryTone::Dialogue},
     {"윤서진",
      "실패한 기록도 주세요. 잘된 것만 모으면 어디서 틀리는지 모르거든요.",
      "",
      StoryTone::Dialogue},
     {"관찰 기록",
      "메모: 물을 주기 전에 흙을 살펴본다.",
      "금빛 벤치 표식에 다가가 스페이스를 눌러 공동밭 일지를 챙기세요.",
      StoryTone::Guide}},
    {{"공동밭 일지",
      "벤치 아래에서 흙 묻은 일지를 찾았다. 물 준 날짜 옆에는 사람 이름이 있었다.",
      "비슷한 글씨가 조금씩 바뀌어 있었다. 먼저 다녀간 사람들의 기록이었다.",
      StoryTone::Narration},
     {"이전 체류자의 메모",
      "처음에는 언제 돌아갈지만 셌다. 나중에는 누구와 차를 마실지 셌다.",
      "",
      StoryTone::Memory},
     {"다른 메모",
      "나는 결국 돌아갔다. 그래도 함께 심은 나무가 자란다는 소식을 듣는다.",
      "",
      StoryTone::Memory},
     {"나",
      "남은 사람의 성공만 남겨 둔 일지가 아니었다.",
      "돌아간 사람이 남긴 방법도 다음 사람의 하루를 돕고 있었다.",
      StoryTone::Memory},
     {"일지 회수",
      "공동밭 일지를 챙겼습니다. 이전 사람의 기록은 지우지 않습니다.",
      "강도윤에게 돌아가 일지를 돌려주고 오늘 할 일을 이야기하세요.",
      StoryTone::Guide}},
    {{"강도윤",
      "찾아 줬군요. 이 장에 '내일도 같이 봅시다'라고 적어 둘까요?",
      "고맙습니다. 오늘은 이것으로 충분히 도와줬어요.",
      StoryTone::Dialogue},
     {"강도윤",
      "나중에 이 일을 다른 사람이 맡아도 일지는 남길 거예요.",
      "사람은 나이가 들고 떠나지만, 함께 배운 방법까지 사라질 필요는 없잖아요.",
      StoryTone::Dialogue},
     {"나", "저도 한 달이 지나면 어떤 선택을 할지 아직 모르겠어요.", "", StoryTone::Dialogue},
     {"강도윤",
      "남을 준비가 되면 남고, 맞지 않으면 돌아가요.",
      "관계를 증명하려고 무리하는 것보다 솔직한 편이 오래 갑니다.",
      StoryTone::Dialogue},
     {"강도윤",
      "서쪽 생활거리 상회의 유리 씨를 만나 보세요.",
      "수확물이 조금 나와도 나눌 수 있는 자리를 알려 줄 거예요.",
      StoryTone::Dialogue},
     {"첫 부탁을 마쳤습니다",
      "경험치 30과 화폐 10을 받았습니다. 함께한 행동이 관계 기록에도 남습니다.",
      "서쪽 이정표에서 길을 확인하고, 길을 따라 생활거리까지 걸어가세요.",
      StoryTone::Guide}},
    {},
    {{"한유리",
      "어서 오세요. 큰 납품 계약은 한 달 뒤에 생각해도 돼요.",
      "오늘은 상자 한 개를 어디에 두는지만 알아봅시다.",
      StoryTone::Dialogue},
     {"나", "아직 팔 수 있는 것도 없는데 괜찮을까요?", "", StoryTone::Dialogue},
     {"한유리",
      "사지 않아도 인사는 똑같이 합니다. 이웃인데요.",
      "조금 휘어진 작물도 공동부엌에서는 쓸모가 있어요.",
      StoryTone::Dialogue},
     {"나", "돌아갈지 정착할지, 그 답을 빨리 정해야 하는 줄 알았어요.", "", StoryTone::Dialogue},
     {"한유리",
      "그건 당신의 한 달이 알려 주겠죠. 모두와 친해질 필요도 없어요.",
      "안부를 묻고, 할 수 있는 약속을 지키고, 쉬는 날도 보내 봐요.",
      StoryTone::Dialogue},
     {"한유리",
      "예전에 살던 분이 만든 작은 진열대도 아직 여기 있어요.",
      "그분이 돌아갔다고 이 자리를 치우지는 않았거든요.",
      StoryTone::Dialogue},
     {"나",
      "나는 성과를 적는 대신 오늘 이름을 나눈 사람들을 적기로 했다.",
      "나중에는 이 하루도 누군가의 시작을 도울지 모른다.",
      StoryTone::Memory},
     {"한유리",
      "먼저 마을마당 텃밭에 씨앗을 심어 보세요. 매일 한 번 돌보면 됩니다.",
      "궁금한 것이 생기면 부탁이 없어도 말을 걸어요.",
      StoryTone::Dialogue},
     {"한 달 살기 시작",
      "접속 중 실제 플레이 120초가 하루입니다. 대화와 도움말에서는 시간이 멈춥니다.",
      "B 관계·생애 일지 / F6 시간 배속 / 30일 뒤 전화로 정착·귀환 결과를 확인합니다.",
      StoryTone::Guide}}};
const char *tutorialGoals[] = {"체험살이 안내장 읽기",
                               "회관 표식 살펴보기",
                               "강도윤에게 첫 인사",
                               "윤서진에게 밭 상태 질문",
                               "벤치에서 공동밭 일지 챙기기",
                               "강도윤에게 일지 반납",
                               "서쪽 이정표에서 생활거리 길 확인",
                               "상회 주인 한유리 만나기"};

game::Vector2 TutorialPosition()
{
    const game::Vector2 positions[] = {
        {0, 0}, {0, 120}, {-160, 80}, {160, 80}, {290, 100}, {-160, 80}, {-520, 0}, {-160, 80}};
    const char *actors[] = {"",
                            "",
                            residents[0].name,
                            residents[1].name,
                            "quest-object-0",
                            residents[0].name,
                            "warp-0",
                            residents[2].name};
    return ActorPosition(actors[tutorialStage], positions[tutorialStage]);
}

float TutorialX()
{
    return TutorialPosition().x;
}

float TutorialY()
{
    return TutorialPosition().y;
}

void TutorialInteract()
{
    if (tutorialStage >= 8)
    {
        return;
    }

    if (tutorialPage >= 0)
    {
        ++tutorialPage;

        if (tutorialPage >= (int)tutorialScenes[tutorialStage].size())
        {
            if (tutorialStage == 2)
            {
                progress[0].stage = 1;
                g_WorldMonitor.Record(game::WorldEventType::QuestAccepted,
                                      0,
                                      questTitles[0],
                                      "player",
                                      MonitorNpcId(0));
                tracked = 0;
            }

            if (tutorialStage == 3)
            {
                progress[0].items = 1;
                g_Life.CompleteStep(0, 0, 1);
                g_WorldMonitor.Record(game::WorldEventType::Relationship,
                                      0,
                                      quests[0][0].reply,
                                      MonitorNpcId(1),
                                      MonitorNpcId(0));
            }


            ++tutorialStage;
            tutorialPage = -1;

            for (bool &key : keys)
            {
                key = false;
            }

            if (tutorialStage == 8)
            {
                tracked = 2;
            }
        }

        SaveWorld();

        return;
    }

    if (tutorialStage == 6)
    {
        if (district == 0 && StandingWarp() == 0)
        {
            tutorialStage = 7;
            sprintf_s(notice,"서쪽 길이 생활거리로 이어집니다. 이정표 너머로 계속 걸어가세요.");
            SaveWorld();
        }
        else
        {
            sprintf_s(notice, "서쪽 이정표에서 생활거리로 이어지는 길을 확인하세요.");
        }

        return;
    }

    const int targetMap = tutorialStage == 7 ? 1 : 0;

    if (district == targetMap && Near(TutorialX(), TutorialY(), tutorialStage == 4 ? 38.f : 65.f))
    {
        if (tutorialStage == 4)
        {
            progress[0].items = 2;
            g_Life.CompleteStep(0, 1, -1);
            g_WorldMonitor.Record(game::WorldEventType::QuestProgress,
                                  0,
                                  "벤치에서 공동밭 일지를 챙겼습니다.",
                                  "player",
                                  MonitorNpcId(0));
        }

        if (tutorialStage == 5)
        {
            Reward(30);
            coins += 10;
        }

        tutorialPage = 0;

        for (bool &key : keys)
        {
            key = false;
        }

        SaveWorld();
    }
    else
    {
        sprintf_s(
            notice, "%s · 대상에게 다가가 스페이스를 누르세요.", tutorialGoals[tutorialStage]);
    }
}

int TutorialPageCount(int stage)
{
    return stage >= 0 && stage < 8 ? (int)tutorialScenes[stage].size() : 0;
}

bool InMemoryScene()
{
    if (memoryView >= 0)
    {
        return true;
    }

    return tutorialStage < 8 && tutorialPage >= 0 &&
           tutorialPage < TutorialPageCount(tutorialStage) &&
           tutorialScenes[tutorialStage][tutorialPage].tone == StoryTone::Memory;
}

bool WatchReturned()
{
    return (g_Life.activeId == 1 &&
            (tutorialStage >= 6 || (tutorialStage == 5 && tutorialPage >= 0))) ||
           progress[0].action || (g_Life.contributions[0] & (1u << 2));
}

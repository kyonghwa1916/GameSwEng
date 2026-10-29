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
    {{"1장 · 너무 늦게 돌아온 사람",
      "전쟁이 끝난 지 몇 해. 나는 오래 떠나 있던 도시로 돌아가는 길에 올랐다.",
      "돌아오겠다고 약속했던 사람에게서, 뒤늦게 편지가 도착했기 때문이다.",
      StoryTone::Narration},
     {"서우의 편지",
      "마지막 전차가 다니는 날, 시계광장에서 만나.",
      "이번에는 내가 하고 싶은 이야기가 있어.",
      StoryTone::Dialogue},
     {"나",
      "봉투 귀퉁이는 여러 번 접혀 있었다. 모르는 소인이 두 개나 찍혀 있었다.",
      "나는 돌아오겠다고 했고, 서우는 기다리겠다고 했다. 그 뒤로 긴 시간이 흘렀다.",
      StoryTone::Dialogue},
     {"나",
      "무슨 말을 먼저 해야 할까. 늦어서 미안하다고? 잘 지냈느냐고?",
      "편지를 주머니에 넣었다. 우선, 약속했던 광장에 가 보자.",
      StoryTone::Dialogue},
     {"이동 배우기",
      "방향키 또는 W·A·S·D로 걸을 수 있습니다.",
      "빛나는 광장 표식에 다가가 스페이스를 누르세요. 대화도 같은 키로 넘깁니다.",
      StoryTone::Guide}},
    {{"시계광장",
      "익숙한 종탑 아래에 낯선 철거 안내가 붙어 있었다.",
      "기다리던 얼굴은 보이지 않았다. 전차 차장 한 명이 주머니를 뒤지고 있었다.",
      StoryTone::Narration},
     {"나",
      "저기요. 서우라는 사람을 찾고 있어요. 이곳에서 만나기로 했는데요.",
      "",
      StoryTone::Dialogue},
     {"장면", "차장은 대답 대신 조끼 안쪽을 한 번 더 두드렸다.", "", StoryTone::Narration},
     {"강도윤",
      "사람 찾는 건 좋은데, 나는 지금 시간을 잃어버렸어.",
      "비유가 아니라 회중시계 말이야. 나이 들면 시계도 주인을 두고 가나 봐.",
      StoryTone::Dialogue},
     {"안내",
      "광장 왼쪽의 강도윤에게 다가가 스페이스를 누르세요.",
      "사람 이름과 머리 위 표시를 보고 대화할 대상을 찾을 수 있습니다.",
      StoryTone::Guide}},
    {{"강도윤",
      "서우? 알지. 매주 전차를 타던 아이야. 그런데 요즘은 통 안 보여.",
      "기다리기로 했다고? 우선 내가 아는 데까지는 말해 줄게.",
      StoryTone::Dialogue},
     {"나", "혹시 어디로 갔는지 아세요?", "", StoryTone::Dialogue},
     {"장면", "차장은 잠깐 생각하다가 신문 가판대 쪽을 가리켰다.", "", StoryTone::Narration},
     {"강도윤",
      "그 전에 시계 좀 찾아줄 수 있겠나. 승객들 물건은 기억하는데 내 건 영…",
      "저 기자 양반이 오늘 나를 봤을 거야. 마지막으로 어디 있었는지 물어봐 줘.",
      StoryTone::Dialogue},
     {"의뢰 수락 · 차장의 잃어버린 시간",
      "관련 아이템: 회중시계 — 아직 찾지 못했습니다.",
      "목표: 광장 오른쪽 윤서진에게 차장을 목격한 장소를 질문하세요.",
      StoryTone::Guide}},
    {{"윤서진",
      "돌아온 사람과 사라진 연인이라. 제목이 벌써 떠오르는데요?",
      "",
      StoryTone::Dialogue},
     {"나",
      "아직 아무 말도 안 했는데요. 그리고 지금은 회중시계를 찾고 있어요.",
      "",
      StoryTone::Dialogue},
     {"윤서진",
      "아. 취재가 조금 빨랐네요. 차장님이라면 가판대 옆 벤치에 계셨어요.",
      "표 가방을 털다가 뭔가 떨어뜨리셨죠. 저는 동전인 줄 알았는데.",
      StoryTone::Dialogue},
     {"나", "벼룩처럼 도망가는 시계는 아니겠네요. 고마워요.", "", StoryTone::Dialogue},
     {"윤서진",
      "서우 씨 이야기도 나중에 들려줘요. 이번에는 먼저 듣겠습니다.",
      "",
      StoryTone::Dialogue},
     {"답변 기록",
      "수첩에 기록: 가판대 옆 벤치 아래를 찾아보자.",
      "오른쪽 위 목표가 바뀌었습니다. 벤치의 회중시계에 다가가 스페이스를 누르세요.",
      StoryTone::Guide}},
    {{"회중시계 발견",
      "벤치 다리 밑에서 작은 금속 뚜껑이 반짝였다.",
      "시계를 집어 들자 뚜껑이 열리고, 멀리서 전차의 종이 울렸다.",
      StoryTone::Narration},
     {"서우", "정말 돌아올 거지?", "", StoryTone::Memory},
     {"나", "응. 오래 걸리지 않을 거야.", "", StoryTone::Memory},
     {"나",
      "나는 창가에서 손을 흔들었다. 전차가 모퉁이를 돌아도 서우는 서 있었다.",
      "오래 걸리지 않을 거라는 말이, 이렇게 오래 남을 줄 몰랐다.",
      StoryTone::Memory},
     {"물건 획득",
      "회중시계 1개를 획득했습니다. 소지품에 추가되었습니다.",
      "이제 강도윤에게 돌아가 스페이스로 시계를 돌려주세요.",
      StoryTone::Guide}},
    {{"강도윤",
      "맞아, 이 시계야. 이 녀석 없이 마지막 운행을 할 뻔했군.",
      "고맙네. 자, 이제 내 차례지.",
      StoryTone::Dialogue},
     {"강도윤",
      "서우는 요 몇 년 승객들 이야기를 받아 적었어. 어디서 타고, 어디서 내리는지.",
      "처음엔 표 검사하러 온 줄 알았지. 나보다 질문을 많이 하더라고.",
      StoryTone::Dialogue},
     {"나", "제게 남기려던 이야기일까요?", "", StoryTone::Dialogue},
     {"강도윤",
      "글쎄. 다 네 이야기였을까? 전차에는 다른 사람도 많이 타니까.",
      "",
      StoryTone::Dialogue},
     {"강도윤",
      "서쪽 월영거리, 다방 잔향에 가 봐. 유리가 서우와 꽤 친했어.",
      "마지막 전차가 다니는 날까지는 아직 시간이 있어. 네가 온 걸 알면 반길 거야.",
      StoryTone::Dialogue},
     {"첫 부탁을 마쳤습니다",
      "경험치 30과 화폐 10을 받았습니다. 도윤의 개인 이야기는 나중에도 이어집니다.",
      "서쪽 파란 워프스테이션의 발판 위에 서서 스페이스를 눌러 월영거리로 이동하세요.",
      StoryTone::Guide}},
    {},
    {{"한유리", "어서 오세요. 커피는… 오늘은 차를 권할게요.", "", StoryTone::Dialogue},
     {"나", "서우를 찾고 있어요. 여기 자주 왔다고 해서요.", "", StoryTone::Dialogue},
     {"한유리",
      "아, 그 돌아온다는 사람? 사진보다 조금 피곤해 보이네요.",
      "찾으면 이것도 전해 주세요. 외상 장부예요. 반가운 얼굴이라고 공짜는 아니거든요.",
      StoryTone::Dialogue},
     {"나", "서우가 떠나기 전에 여기서 절 기다렸나요?", "", StoryTone::Dialogue},
     {"한유리", "기다리기도 했겠죠. 하지만 여기서 그것만 한 건 아니에요.", "", StoryTone::Dialogue},
     {"한유리",
      "음반을 골랐고, 제 신메뉴를 혹평했고, 바쁠 땐 설거지도 도왔어요.",
      "창가 자리에서 편지를 쓰다가, 극장으로 뛰어가기도 했고요.",
      StoryTone::Dialogue},
     {"나",
      "내가 모르는 서우의 하루가, 이 도시에는 여전히 남아 있었다.",
      "나는 행방부터 묻고 싶었지만, 처음으로 어떤 하루였는지가 궁금해졌다.",
      StoryTone::Dialogue},
     {"한유리",
      "급하지 않으면 한 잔 마시고 가요. 극장의 하린도 만나 보고요.",
      "서우가 남긴 것들을 찾다 보면, 어디로 가고 싶었는지도 알게 되겠죠.",
      StoryTone::Dialogue},
     {"1장 완료 · 내가 모르는 너의 하루",
      "이제 다섯 지역을 자유롭게 탐험하며 주민들의 이야기를 들을 수 있습니다.",
      "[탭] 의뢰 일지 · [스페이스] 상호작용 · [J] 공격 · [F5] 저장 · [F9] 불러오기",
      StoryTone::Guide}}};
const char *tutorialGoals[] = {"서우의 편지 읽기",
                               "광장 표식 조사",
                               "강도윤과 대화",
                               "윤서진에게 질문",
                               "벤치 아래 회중시계 찾기",
                               "강도윤에게 시계 반환",
                               "서쪽 발판에서 월영거리로 이동",
                               "한유리와 대화"};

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
                g_WorldMonitor.Record(game::WorldEventType::Rumor,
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
            Travel(1);
            tutorialStage = 7;
            SaveWorld();
        }
        else
        {
            sprintf_s(notice, "서쪽 파란 발판 위에 서서 스페이스를 누르세요.");
        }

        return;
    }

    const int targetMap = tutorialStage == 7 ? 1 : 0;

    if (district == targetMap && Near(TutorialX(), TutorialY(), tutorialStage == 4 ? 38.f : 65.f))
    {
        if (tutorialStage == 4)
        {
            progress[0].items = 2;
            g_WorldMonitor.Record(game::WorldEventType::QuestProgress,
                                  0,
                                  "벤치 아래에서 회중시계를 찾았습니다.",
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
    return tutorialStage >= 6 || (tutorialStage == 5 && tutorialPage >= 0);
}

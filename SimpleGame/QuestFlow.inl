// Each request has its own ordered objectives. NPC dialogue never depends on that
// NPC's own quest being completed. items now stores the completed objective count.
struct QuestStep
{
    int npc, map;
    float x, y;
    const char *goal;
    const char *item;
    const char *reply;
    bool memory;
    bool choice;
};

const std::vector<QuestStep> quests[] = {
    {{1,
      0,
      0,
      0,
      "윤서진에게 목격 장소 질문",
      "회중시계 · 미발견",
      "가판대 옆 벤치에서 표 가방을 정리하시던데요. 벤치 아래를 찾아보세요.",
      false,
      false},
     {-1,
      0,
      290,
      100,
      "가판대 옆 벤치 아래 조사",
      "회중시계 · 미발견",
      "벤치 아래에서 차장의 회중시계를 찾았습니다.",
      true,
      false},
     {0,
      0,
      0,
      0,
      "강도윤과 마지막 운행 이야기",
      "회중시계 · 반환할 물건",
      "시계를 찾아줘서 고맙네. 시간보다 중요한 건 기다리는 사람이지. 마지막 전차는 어떻게 할까?",
      false,
      true}},
    {{5,
      3,
      0,
      0,
      "정세연에게 주소 변경 질문",
      "취재 수첩 · 지급",
      "옛 주소는 철거 계획에서 누락됐습니다. 문정임 씨가 그 집을 기억합니다.",
      false,
      false},
     {6,
      4,
      0,
      0,
      "문정임에게 거주자와 공개 범위 질문",
      "세연의 답변 · 기록됨",
      "그 집에서 편지를 기다리던 사람이 있었지. 내 이름과 이 증언은 써도 좋아.",
      true,
      false},
     {1,
      0,
      0,
      0,
      "윤서진에게 두 답변 전달",
      "취재 수첩 · 답변 2개",
      "직접 들으니 달리 보이네요. 동의한 이름을 밝힐까요, 익명으로 남길까요?",
      false,
      true}},
    {{-1,
      1,
      -300,
      105,
      "다방 카운터 보관함 조사",
      "푸른 음반 · 미발견",
      "푸른 라벨 음반을 찾았습니다. 잃어버린 게 아니라 잘못 꽂아 두었군요.",
      false,
      false},
     {2,
      1,
      0,
      0,
      "한유리에게 음반 반환",
      "푸른 음반 · 소지",
      "이 도입부, 기억나나요? 오늘은 어떤 노래를 함께 들을까요?",
      true,
      true}},
    {{2,
      1,
      0,
      0,
      "한유리에게 옛 공연 결말 질문",
      "등불 소품 · 지급",
      "마지막에 빈 의자 옆 등불만 남았어요. 떠난 이를 기다리는 장면이었죠.",
      true,
      false},
     {-1,
      1,
      310,
      110,
      "극장 무대에 등불 설치",
      "등불 소품 · 소지",
      "등불을 무대에 설치했습니다. 하린에게 들은 이야기를 전하세요.",
      false,
      false},
     {3,
      1,
      0,
      0,
      "하린에게 답변 전달·결말 선택",
      "등불 소품 · 설치됨",
      "기다리는 결말도 좋지만, 문을 열고 나가는 결말은 어떨까요?",
      false,
      true},
     {-1,
      1,
      310,
      110,
      "무대에서 리허설 관람",
      "공연 대본 · 선택됨",
      "등불이 켜지고 하린이 마지막 대사를 읊습니다. 내일도 우리 이야기는 이어질 거예요.",
      false,
      false}},
    {{-1,
      2,
      -300,
      110,
      "닻 표식의 화물 상자 조사",
      "닻 표식 의뢰서 · 지급",
      "닻 표식 상자에서 봉인된 기록 꾸러미와 편지를 찾았습니다.",
      true,
      false},
     {4,
      2,
      0,
      0,
      "태오와 편지·배달 우선순위 선택",
      "기록 꾸러미 · 소지",
      "편지를 먼저 읽어도 좋아. 다만 이웃의 기록은 꼭 정임 씨에게 돌려줘.",
      false,
      true},
     {6,
      4,
      0,
      0,
      "문정임에게 꾸러미 전달",
      "기록 꾸러미 · 소지",
      "잘 받았어. 이건 우리 골목의 기록이야. 태오에게 수령 확인서를 가져가 줘.",
      false,
      false},
     {-1,
      2,
      100,
      110,
      "부두 우편함에서 편지 확인",
      "수령 확인서 · 소지",
      "편지에는 떠나기 전에 이 도시 사람들의 이야기를 남기고 싶었다고 적혀 있습니다.",
      false,
      false}},
    {{-1,
      4,
      -320,
      105,
      "사진과 수선소 옆 집 표찰 대조",
      "옛 사진·빈 지도 · 지급",
      "우물과 계단의 위치가 사진과 일치합니다. 지도에 이 집을 기록했습니다.",
      true,
      false},
     {6,
      4,
      0,
      0,
      "문정임에게 기록 공개 동의 확인",
      "복원 지도 · 위치 확인됨",
      "집의 위치와 내가 동의한 이야기는 공개해도 좋아. 다른 사람의 편지는 가려 줘.",
      false,
      false},
     {5,
      3,
      0,
      0,
      "세연에게 위치 보고·전시 선택",
      "복원 지도 · 동의 확인됨",
      "지도 밖에 있던 집을 다시 남깁니다. 어떤 방식으로 전시할까요?",
      false,
      true}},
    {{-1,
      4,
      -280,
      115,
      "수선소 선반에서 전구 회수",
      "전구 · 0/1",
      "깨지지 않은 전구를 찾았습니다.",
      false,
      false},
     {-1,
      4,
      140,
      120,
      "골목 작업대에서 전선 회수",
      "전선 · 0/1",
      "사용할 수 있는 전선을 챙겼습니다.",
      false,
      false},
     {-1,
      4,
      310,
      60,
      "마당에서 받침 회수",
      "받침 · 0/1",
      "튼튼한 받침을 찾았습니다. 정임에게 부품을 가져가세요.",
      false,
      false},
     {6,
      4,
      0,
      0,
      "정임에게 부품 전달",
      "전구·전선·받침 · 소지",
      "전선 연결, 전구 끼우기, 점등 순서야. 어릴 때 네 장난감도 이렇게 고쳤지.",
      true,
      false},
     {-1,
      4,
      140,
      120,
      "작업대에서 전등 수리",
      "전등 · 조립 대기",
      "전선 연결 → 전구 끼우기 → 점등. 순서대로 수리하세요.",
      false,
      false},
     {6,
      4,
      0,
      0,
      "정임과 전등 형태 선택",
      "완성 전등 · 소지",
      "옛 마당에 남길까, 이사 가는 이웃들이 가져갈 수 있게 할까?",
      false,
      true},
     {-1,
      4,
      310,
      60,
      "공동 마당에 전등 설치",
      "완성 전등 · 소지",
      "마당에 불이 켜졌습니다. 정임에게 마지막으로 알려 주세요.",
      false,
      false}}};
const char *questTitles[] = {"마지막 종이 울리기 전에",
                             "지워진 주소",
                             "다시 흐르는 노래",
                             "아직 끝나지 않은 막",
                             "보내지 못한 짐",
                             "지도 밖의 집",
                             "오늘도 불을 켜는 사람"};
int talkNpc = -1, readQuest = -1, acceptedQuest = -1, repairOrder = 0;
QuestStep readSnapshot = {};
bool readCommitted = false, readMemory = false;
bool repairing = false;
std::vector<int> talkOptions;

const QuestStep *CurrentStep(int q)
{
    return progress[q].stage == 1 && progress[q].items < (int)quests[q].size()
               ? &quests[q][progress[q].items]
               : nullptr;
}

const char *GoalText(int q)
{
    const auto *s = CurrentStep(q);

    return s                        ? s->goal
           : progress[q].stage == 0 ? "주민에게 의뢰 수락"
           : progress[q].stage == 3 ? "의뢰 완료"
                                    : "의뢰인에게 보고";
}

const char *ItemText(int q)
{
    if (q == 0 && (WatchReturned() || progress[0].action) && progress[0].items == 2)
    {
        return "회중시계 · 반환됨";
    }

    if (q == 2 && progress[q].action)
    {
        return "푸른 음반 · 반환됨";
    }

    const auto *s = CurrentStep(q);

    return s                        ? s->item
           : progress[q].stage == 0 ? "수락하면 관련 아이템 표시"
                                    : "관련 물품 · 처리 완료";
}

bool QuestModal()
{
    return talkNpc >= 0 || readQuest >= 0 || acceptedQuest >= 0 || repairing;
}

void ClearQuestModal()
{
    if (readMemory && readQuest >= 0)
    {
        memoryView = readQuest;
    }

    talkNpc = readQuest = acceptedQuest = -1;
    repairing = false;
    repairOrder = 0;
    readCommitted = readMemory = false;
    talkOptions.clear();
}

void AdvanceQuest(int q)
{
    const auto *s = CurrentStep(q);

    if (!s)
    {
        return;
    }

    bool remember = s->memory;
    g_WorldMonitor.Record(
        game::WorldEventType::QuestProgress, district, s->goal, "player", MonitorNpcId(q));
    ++progress[q].items;
    progress[q].action = 0;
    // The letter was already read when choosing it before the delivery.
    if (q == 4 && progress[q].choice == 1 && progress[q].items == 3)
    {
        ++progress[q].items;
    }

    if (progress[q].items == (int)quests[q].size())
    {
        progress[q].stage = 2;
    }

    if (remember)
    {
        memoryView = q;
    }

    SaveWorld();
    sprintf_s(notice, "%s", GoalText(q));
}

void FinishRequest(int q)
{
    if (q < 0 || q >= 7 || progress[q].stage != 2)
    {
        return;
    }
    progress[q].stage = 3;
    g_WorldMonitor.Record(game::WorldEventType::QuestCompleted,
                          residents[q].map,
                          questTitles[q],
                          "player",
                          MonitorNpcId(q));
    Reward(90);
    coins += 40;
    SaveWorld();
    sprintf_s(notice, "의뢰 완료: 경험치 +90, 화폐 +40.");
}

void StartStep(int q)
{
    const auto *s = CurrentStep(q);

    if (!s)
    {
        return;
    }

    tracked = q;
    readQuest = q;
    talkNpc = -1;
    readSnapshot = *s;
    if (q == 1 && s->npc >= 0)
    {
        g_WorldMonitor.Record(
            game::WorldEventType::Rumor, district, s->reply, MonitorNpcId(s->npc), MonitorNpcId(q));
    }
    readCommitted = false;
    readMemory = false;
    // Physical actions commit atomically before announcing acquisition/installation.
    if (!s->choice && !(q == 6 && progress[q].items == 4))
    {
        readMemory = s->memory;
        AdvanceQuest(q);
        memoryView = -1;
        readCommitted = true;
    }
    else if (s->choice)
    {
        progress[q].action = 1;
        SaveWorld();
    }
}

void SelectDialogue(int value)
{
    if (talkNpc < 0 || value < 1 || value > (int)talkOptions.size())
    {
        return;
    }

    int q = talkOptions[value - 1];
    talkNpc = -1;
    tracked = q;

    if (progress[q].stage == 0)
    {
        progress[q].stage = 1;
        g_WorldMonitor.Record(game::WorldEventType::QuestAccepted,
                              residents[q].map,
                              questTitles[q],
                              "player",
                              MonitorNpcId(q));
        acceptedQuest = q;
        SaveWorld();
        sprintf_s(notice, "의뢰 수락: %s", questTitles[q]);
    }
    else if (CurrentStep(q))
    {
        StartStep(q);
    }
    else if (progress[q].stage == 2)
    {
        FinishRequest(q);
    }
    else
    {
        sprintf_s(notice, "%s: 당신이 함께해 준 이야기를 기억해요.", residents[q].name);
    }
}

void QuestInteract()
{
    if (memoryView >= 0)
    {
        memoryView = -1;

        return;
    }

    if (acceptedQuest >= 0)
    {
        acceptedQuest = -1;

        return;
    }

    if (readQuest >= 0)
    {
        int q = readQuest;
        readQuest = -1;

        if (readCommitted)
        {
            readCommitted = false;

            if (readMemory)
            {
                memoryView = q;
            }

            readMemory = false;

            return;
        }

        const auto *s = CurrentStep(q);

        if (!s)
        {
            return;
        }

        if (q == 6 && progress[q].items == 4)
        {
            repairing = true;
            repairOrder = 0;

            return;
        }

        if (s->choice)
        {
            pendingChoice = q;

            return;
        }

        AdvanceQuest(q);

        return;
    }

    if (QuestModal() || pendingChoice >= 0 || confirmReset)
    {
        return;
    }

    int warp = StandingWarp();

    if (warp >= 0)
    {
        const int dest[] = {1, 4, 3, 2};
        Travel(district == 0 ? dest[warp] : 0);

        return;
    }

    for (int n = 0; n < 7; ++n)
    {
        if (residents[n].map == district &&
            NearActor(residents[n].name, {residents[n].x, residents[n].y}))
        {
            talkOptions.clear();

            for (int q = 0; q < 7; ++q)
            {
                const auto *s = CurrentStep(q);

                if (s && s->npc == n)
                {
                    talkOptions.push_back(q);
                }
            }

            if (progress[n].stage != 1)
            {
                talkOptions.push_back(n);
            }

            if (talkOptions.empty())
            {
                sprintf_s(notice, "%s", GoalText(n));

                return;
            }

            talkNpc = n;

            return;
        }
    }

    for (int offset = 0; offset < 7; ++offset)
    {
        int q = (tracked + offset) % 7;
        const auto *s = CurrentStep(q);

        if (s && s->npc < 0 && s->map == district &&
            NearActor("quest-object-" + std::to_string(q), {s->x, s->y}, 38))
        {
            StartStep(q);

            return;
        }
    }

    sprintf_s(notice, "추적 중인 의뢰의 목적 지역과 대상을 확인하세요. [탭] 일지");
}

void QuestChoice(int value)
{
    if (talkNpc >= 0)
    {
        SelectDialogue(value);

        return;
    }

    if (repairing)
    {
        const int order[] = {2, 1, 3};

        if (value == order[repairOrder])
        {
            ++repairOrder;

            if (repairOrder == 3)
            {
                repairing = false;
                AdvanceQuest(6);
            }
            else
            {
                sprintf_s(notice, "다음 작업을 선택하세요.");
            }
        }
        else
        {
            repairOrder = 0;
            sprintf_s(notice, "순서가 다릅니다. 부품 손실 없이 다시 시도하세요.");
        }

        return;
    }

    if (value < 1 || value > 2 || memoryView >= 0 || QuestModal())
    {
        return;
    }

    if (pendingChoice >= 0)
    {
        int q = pendingChoice;
        pendingChoice = -1;
        progress[q].choice = value;
        g_WorldMonitor.Record(game::WorldEventType::Choice,
                              district,
                              value == 1 ? residents[q].a : residents[q].b,
                              "player",
                              MonitorNpcId(q));
        AdvanceQuest(q);

        if (q == 4 && value == 1)
        {
            sprintf_s(notice, "편지: 떠나기 전에 이 도시 사람들의 이야기를 남기고 싶었어.");
        }

        return;
    }

    if (Completed() == 7 && ending == 0)
    {
        ending = value;
        g_WorldMonitor.Record(game::WorldEventType::Choice,
                              district,
                              value == 1 ? "옛 약속을 따라 떠난 후 돌아오는 엔딩"
                                         : "새로운 인연 곁에 남는 엔딩",
                              "player");
        SaveWorld();
        sprintf_s(notice,
                  value == 1 ? "약속을 따라 떠났던 당신은 훗날 돌아옵니다."
                             : "당신은 새로운 인연 곁에 남습니다.");
    }
}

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
      "윤서진에게 공동밭의 흙 상태 질문",
      "공동밭 일지 · 미확인",
      "겉흙만 보지 말고 아래 흙도 만져 보세요. 일지는 가판대 옆 벤치에 두었어요.",
      false,
      false},
     {-1,
      0,
      290,
      100,
      "벤치에서 공동밭 일지 챙기기",
      "공동밭 일지 · 미발견",
      "여러 체류자가 남긴 물 주기와 휴식 기록을 찾았습니다.",
      true,
      false},
     {0,
      0,
      0,
      0,
      "강도윤과 감당할 작업량 선택",
      "공동밭 일지 · 반납할 기록",
      "혼자 할 한 고랑도, 함께 나눌 한 고랑도 좋아요. 할 수 있는 만큼 정해 봅시다.",
      false,
      true}},
    {{5,
      3,
      0,
      0,
      "정세연에게 과수원 관찰 질문",
      "재배 메모 · 빈칸",
      "잎이 처진 시간과 흙 상태를 같이 적어 보세요. 잘 자란 날만 기록할 필요는 없어요.",
      false,
      false},
     {6,
      4,
      0,
      0,
      "문정임에게 쉬운 설명인지 물어보기",
      "관찰 답변 · 기록됨",
      "한 번에 다 알려 주기보다 오늘 해 볼 한 가지만 적으면 어떨까?",
      true,
      false},
     {1,
      0,
      0,
      0,
      "윤서진과 재배 메모 표현 선택",
      "재배 메모 · 답변 두 개",
      "문장과 그림, 어느 쪽이 다음 새 이웃에게 친절할까요? 두 방법 모두 남겨 둘 수도 있겠죠.",
      false,
      true}},
    {{-1,
      1,
      -300,
      105,
      "상회 보관함에서 빈 출하 상자 찾기",
      "빈 출하 상자 · 미발견",
      "깨끗한 재사용 상자를 찾았습니다. 수확이 적어도 담아 둘 자리가 생겼습니다.",
      false,
      false},
     {2,
      1,
      0,
      0,
      "한유리에게 상자 반환·나눔 방식 선택",
      "빈 출하 상자 · 소지",
      "누구나 놓고 가는 진열대와 직접 건네는 자리, 어떤 나눔을 먼저 해 볼까요?",
      true,
      true}},
    {{2,
      1,
      0,
      0,
      "한유리에게 남는 작물 수요 질문",
      "공동부엌 메모 · 지급",
      "모양이 달라도 국에 넣으면 맛은 같아요. 하린 씨가 소량도 쓸 수 있다고 했어요.",
      true,
      false},
     {-1,
      1,
      310,
      110,
      "공동 식탁에 작은 등불 설치",
      "식탁 등불 · 소지",
      "식탁에 불을 밝혔습니다. 이웃이 앉을 자리를 하린과 이야기하세요.",
      false,
      false},
     {3,
      1,
      0,
      0,
      "백하린과 식탁을 여는 방식 선택",
      "식탁 등불 · 설치됨",
      "같은 시간에 모일까요, 각자 편할 때 들를까요? 어느 쪽도 빠진 사람을 탓하지 않아요.",
      false,
      true},
     {-1,
      1,
      310,
      110,
      "공동 식탁의 첫 자리 살펴보기",
      "함께 쓸 식탁 · 준비됨",
      "의자 한 칸을 비워 두었습니다. 오늘 오지 않은 이웃도 다음에 앉을 수 있습니다.",
      false,
      false}},
    {{-1,
      2,
      -300,
      110,
      "들녘 창고에서 도구 꾸러미 챙기기",
      "도구 대여표 · 지급",
      "빌린 도구와 점검 메모를 챙겼습니다. 다음 사용자가 기다리고 있습니다.",
      true,
      false},
     {4,
      2,
      0,
      0,
      "오태오와 점검·반납 순서 선택",
      "대여 도구 · 소지",
      "메모를 먼저 읽어도 좋아요. 도구는 정임 씨에게 꼭 돌려주세요.",
      false,
      true},
     {6,
      4,
      0,
      0,
      "문정임에게 빌린 도구 돌려주기",
      "대여 도구 · 반납할 물건",
      "잘 받았어. 돌려준 날짜를 적어 둘게. 다음 사람도 이 도구를 쓸 수 있겠네.",
      false,
      false},
     {-1,
      2,
      100,
      110,
      "창고 게시판에서 점검 메모 읽기",
      "도구 반납 확인 · 소지",
      "도구를 쓰기 전 나사와 손잡이를 확인한다는 메모를 읽었습니다.",
      false,
      false}},
    {{-1,
      4,
      -320,
      105,
      "공동텃밭 옆 그늘 표찰 살펴보기",
      "그늘 관찰 지도 · 지급",
      "앞서 살던 이웃이 심은 나무였습니다. 남긴 그늘을 지도에 표시했습니다.",
      true,
      false},
     {6,
      4,
      0,
      0,
      "문정임에게 기록 공개 동의 묻기",
      "그늘 지도 · 위치 확인",
      "나무와 내가 동의한 이야기만 남겨 줘. 다른 사람의 사정까지 적을 필요는 없지.",
      false,
      false},
     {5,
      3,
      0,
      0,
      "정세연과 다음 이웃에게 남길 기록 선택",
      "그늘 지도 · 동의 확인",
      "사람의 이름과 돌본 방법, 무엇을 앞에 둘까요? 다음 사람이 쉬어 갈 지도를 만들어요.",
      false,
      true}},
    {{-1,
      4,
      -280,
      115,
      "텃밭 선반에서 전구 챙기기",
      "전구 · 0/1",
      "쓸 수 있는 전구를 찾았습니다. 무리하지 않고 하나씩 챙깁니다.",
      false,
      false},
     {-1,
      4,
      140,
      120,
      "공동 작업대에서 전선 챙기기",
      "전선 · 0/1",
      "남는 전선을 챙겼습니다. 꼭 새것을 사지 않아도 함께 고칠 수 있습니다.",
      false,
      false},
     {-1,
      4,
      310,
      60,
      "마당에서 조명 받침 챙기기",
      "받침 · 0/1",
      "튼튼한 받침을 찾았습니다. 문정임에게 부품을 가져가세요.",
      false,
      false},
     {6,
      4,
      0,
      0,
      "문정임에게 부품 전달",
      "전구·전선·받침 · 소지",
      "전선 연결, 전구 끼우기, 점등 순서야. 오늘 다 못 해도 괜찮으니 안전하게 하자.",
      true,
      false},
     {-1,
      4,
      140,
      120,
      "작업대에서 마당 조명 수리",
      "마당 조명 · 조립 대기",
      "전선 연결 → 전구 끼우기 → 점등. 다음 이웃도 쓸 수 있도록 고칩니다.",
      false,
      false},
     {6,
      4,
      0,
      0,
      "문정임과 조명을 나누는 방식 선택",
      "완성 조명 · 소지",
      "마당에 두고 함께 볼까, 필요한 이웃이 빌려 가게 할까?",
      false,
      true},
     {-1,
      4,
      310,
      60,
      "공동 마당에 조명 놓기",
      "완성 조명 · 소지",
      "조명을 놓았습니다. 먼저 떠나는 사람이 생겨도 이 불은 다음 사람을 맞습니다.",
      false,
      false}}};
const char *questTitles[] = {"공동밭의 첫 줄",
                             "한 장으로 충분한 재배 메모",
                             "조금만 나눠도 괜찮아",
                             "빈 의자 하나",
                             "빌려 쓴 도구의 다음 사람",
                             "지도에 없는 그늘",
                             "오늘도 함께 켜는 불"};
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

    const char *raw = s                        ? s->goal
                      : progress[q].stage == 0 ? "주민에게 작은 부탁 듣기"
                      : progress[q].stage == 3 ? "작은 부탁 완료"
                                               : "부탁한 이웃에게 보고";
    static std::array<std::string, 7> descriptions;
    descriptions[q] = CurrentStoryText(raw);
    return descriptions[q].c_str();
}

const char *ItemText(int q)
{
    if (q == 0 && (WatchReturned() || progress[0].action) && progress[0].items == 2)
    {
        return "공동밭 일지 · 반납됨";
    }

    if (q == 2 && progress[q].action)
    {
        return "빈 출하 상자 · 반환됨";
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
    g_Life.CompleteStep(q, progress[q].items, s->npc);
    ++progress[q].items;
    progress[q].action = 0;
    // The tool-care note was already read when choosing it before returning the tools.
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
    g_Life.CompleteRequest(q);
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
        g_WorldMonitor.Record(game::WorldEventType::Relationship,
                              district,
                              s->reply,
                              MonitorNpcId(s->npc),
                              MonitorNpcId(q));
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
        sprintf_s(notice, "%s 방향입니다. 연결된 길을 따라 걸어가세요.", districtNames[dest[warp]]);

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
        g_Life.RecordChoice(q, value);
        g_WorldMonitor.Record(game::WorldEventType::Choice,
                              district,
                              value == 1 ? residents[q].a : residents[q].b,
                              "player",
                              MonitorNpcId(q));
        AdvanceQuest(q);

        if (q == 4 && value == 1)
        {
            sprintf_s(notice, "점검 메모: 도구를 쓰기 전 나사와 손잡이를 살핀다.");
        }

        return;
    }
}

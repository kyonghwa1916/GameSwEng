// Code-native pixel sprites: transparent dots and a small shared palette.
const Color ink = {.23f, .29f, .24f}, gold = {.57f, .33f, .13f}, paper = {.27f, .32f, .26f};
const Color textLight = {.25f, .30f, .26f}, muted = {.43f, .48f, .42f};
const Color dialogueColor = {.29f, .32f, .25f}, guideColor = {.22f, .43f, .37f},
            narrationColor = {.43f, .45f, .36f};

void PixelSprite(float x, float y, const char *art, int width, int height, float size, Color coat)
{
    struct Variant
    {
        const char *art;
        int width, height;
        float size;
        Color coat;
        const game::RectMesh *mesh;
    };

    static std::vector<Variant> variants;
    const game::RectMesh *mesh = nullptr;
    for (const auto &variant : variants)
    {
        if (variant.art == art && variant.width == width && variant.height == height &&
            variant.size == size && variant.coat.r == coat.r && variant.coat.g == coat.g &&
            variant.coat.b == coat.b)
        {
            mesh = variant.mesh;
            break;
        }
    }
    if (!mesh)
    {
        std::ostringstream key;
        key.imbue(std::locale::classic());
        key << g_GeometryRevision << "sprite/" << std::string(art, width * height) << '/' << width
            << '/' << height << '/' << std::hexfloat << size << '/' << coat.r << '/' << coat.g
            << '/' << coat.b;
        mesh = &g_MeshCache.Get(key.str(),
                                [=]()
                                {
                                    game::RectMesh result;
                                    const Color palette[] = {ink,
                                                             coat,
                                                             {.93f, .68f, .45f},
                                                             {.17f, .12f, .14f},
                                                             paper,
                                                             gold,
                                                             {.22f, .44f, .50f}};
                                    for (int row = 0; row < height; ++row)
                                    {
                                        for (int col = 0; col < width; ++col)
                                        {
                                            const char c = art[row * width + col];
                                            if (c >= '0' && c <= '6')
                                            {
                                                const Color color = palette[c - '0'];
                                                result.push_back({(col - width / 2.f + .5f) * size,
                                                                  (height - row - .5f) * size,
                                                                  size / 2,
                                                                  size / 2,
                                                                  color.r,
                                                                  color.g,
                                                                  color.b});
                                            }
                                        }
                                    }
                                    return result;
                                });
        variants.push_back({art, width, height, size, coat, mesh});
    }
    DrawMesh(*mesh, x, y);
}

void Person(float x, float y, Color coat, bool walking = false)
{
    DrawBox(x, y - 2, 16, 4, ink);
    const char *sprite = "...00000...."
                         "..0333330..."
                         ".033333330.."
                         "..0222220..."
                         "..0202020..."
                         "...02220...."
                         "..0111110..."
                         ".021151120.."
                         ".021111120.."
                         "..0111110..."
                         "...00.00...."
                         "..000.000...";
    float step = walking ? ((int)((glfwGetTime() * 1000.0) / 140) % 2) * 3.f : 0;
    PixelSprite(x, y + step, sprite, 12, 12, 3, coat);
}

// Item icons share the same visual language in the world and in inventory slots.
void ItemIcon(float x, float y, int kind, float s = 3)
{
    const char *art = kind == 0   ? "..00000..."
                                    "..044440.."
                                    "..045540.."
                                    "..044440.."
                                    "..045540.."
                                    "..044440.."
                                    "..000000.."
                                    ".........."
                      : kind == 1 ? "....00...."
                                    "...0440..."
                                    "...0440..."
                                    "...0440..."
                                    "..055550.."
                                    "....10...."
                                    "....10...."
                                    "....00...."
                      : kind == 2 ? "...0000..."
                                    "..055550.."
                                    ".05545550."
                                    ".05454550."
                                    ".05545550."
                                    "..055550.."
                                    "...0000..."
                                    ".........."
                                  : ".....4...."
                                    "....44...."
                                    "...445...."
                                    "..44444..."
                                    "....44...."
                                    "...44....."
                                    "...4......"
                                    "..........";
    PixelSprite(x, y, art, 10, 8, s, gold);
}

void BuildingPixels(float x, Color wall)
{
    DrawBox(x + 12, 212, 196, 75, ink);
    DrawBox(x, 230, 186, 68, wall);

    for (int y = 175; y < 290; y += 18)
    {
        for (int col = -170; col < 180; col += 38)
        {
            DrawBox(x + col + (y % 36 ? 8 : 0), (float)y, 15, 1, {.20f, .20f, .23f});
        }
    }

    DrawBox(x, 302, 196, 8, ink);
    DrawBox(x, 317, 180, 8, {.23f, .18f, .24f});
    DrawBox(x, 329, 166, 4, {.39f, .29f, .32f});

    for (int col = -130; col <= 130; col += 65)
    {
        DrawBox(x + col, 248, 19, 27, ink);
        DrawBox(x + col, 248, 14, 22, {1.8f, .85f, .25f});
        DrawBox(x + col, 248, 2, 22, wall);
        DrawBox(x + col, 247, 15, 2, wall);
        DrawBox(x + col, 220, 22, 3, paper);
    }

    DrawBox(x, 181, 20, 26, ink);
    DrawBox(x, 181, 14, 22, {.24f, .15f, .12f});
    DrawBox(x + 8, 183, 2, 2, gold);

    for (int a = -3; a <= 3; ++a)
    {
        DrawBox(x + a * 24, 209, 12, 6, a % 2 ? paper : gold);
    }
}

// UI coordinates are independent of the world camera, in a 1280 x 720 canvas.
void UiBox(float x, float y, float w, float h, Color c)
{
    DrawBox(g_PlayerX + x - 640, g_PlayerY + 360 - y, w / 2, h / 2, c);
}

void UiText(float x, float y, const char *s, Color c = textLight, float width = 0)
{
    DrawText((x + g_DrawOrigin.x) / 640 - 1,
             1 - (y - g_DrawOrigin.y) / 360,
             s,
             c,
             width > 0 ? width : (std::max)(1.f, 1260 - x));
}

void UiParagraph(float x,
                 float y,
                 float width,
                 const char *text,
                 Color c = textLight,
                 int maxLines = 3,
                 float lineHeight = 26)
{
    DrawText((x + g_DrawOrigin.x) / 640 - 1,
             1 - (y - g_DrawOrigin.y) / 360,
             text,
             c,
             width,
             maxLines,
             lineHeight);
}

void Panel(float x, float y, float w, float h)
{
    UiBox(x + 2, y + 4, w, h, {.38f, .43f, .33f});
    UiBox(x, y, w, h, {.64f, .69f, .55f});
    UiBox(x, y, w - 3, h - 3, {.96f, .95f, .88f});
    UiBox(x, y - h / 2 + 2, w - 12, 2, {.79f, .73f, .53f});
}

void UiIcon(float x, float y, int kind)
{
    ItemIcon(g_PlayerX + x - 640, g_PlayerY + 360 - y, kind, 3);
}

void Meter(float x, float y, float w, float ratio, Color c)
{
    ratio = (std::max)(0.f, (std::min)(1.f, ratio));
    UiBox(x + w / 2, y, w, 12, ink);

    if (ratio > 0)
    {
        UiBox(x + w * ratio / 2, y, w * ratio, 8, c);
    }
}

int ItemCount(int bits)
{
    return (bits & 1) + ((bits >> 1) & 1) + ((bits >> 2) & 1);
}

#include "LifeUi.inl"
#include "QuestUi.inl"
#include "TutorialUi.inl"

void DrawVitals()
{
    char line[256];
    Panel(182, 64, 332, 104);
    UiText(32, 37, "한 달의 이웃", gold);
    sprintf_s(line, "%d세", g_Life.Age());
    UiText(266, 37, line, muted);
    UiText(32, 65, "적응");
    Meter(82, 60, 175, g_Life.adaptation / 100.f, {.30f, .66f, .55f});
    sprintf_s(line, "%d", g_Life.adaptation);
    UiText(270, 65, line);
    UiText(32, 91, "관계");
    Meter(82, 86, 175, g_Life.CommunityScore() / 100.f, {.37f, .59f, .72f});
    sprintf_s(line, "%d", g_Life.CommunityScore());
    UiText(270, 91, line, muted);
}

void DrawDistrictHud()
{
    char line[256];
    Panel(640, 37, 350, 50);
    sprintf_s(line,
              "%s · %d일차 · %02d시",
              districtNames[district],
              g_Life.day,
              static_cast<int>(clockTime));
    UiText(482, 43, line, paper, 320);
}

void DrawQuestTracker()
{
    if (tutorialStage < 8)
    {
        return;
    }
    char line[512];
    Panel(1108, 98, 312, 172);
    UiText(970, 38, "오늘 이어가는 작은 부탁", gold);
    UiText(970, 66, questTitles[tracked], textLight, 278);
    UiParagraph(970, 93, 278, GoalText(tracked), paper, 2, 22);
    const auto *active = CurrentStep(tracked);
    sprintf_s(line, "목적지  %s", districtNames[active ? active->map : residents[tracked].map]);
    UiText(970, 141, line, guideColor, 278);
    sprintf_s(
        line, "단계 %d / %d   [탭] 일지", progress[tracked].items, (int)quests[tracked].size());
    UiText(970, 169, line, muted, 278);
    Panel(1108, 238, 312, 88);
    sprintf_s(line,
              "체류자 %d · %s · 시간 %d배속",
              g_Life.activeId,
              game::OutcomeName(g_Life.outcome),
              lifeTimeScale);
    UiText(970, 222, line, guideColor, 278);
    sprintf_s(line, "안정된 생활 %d / 7일 · 30일 뒤 전화", g_Life.stableDays);
    UiText(970, 250, line, paper, 278);
    UiText(970, 274, "[B] 일지  [F6] 시간 배속", muted, 278);
}

void DrawNoticeHud()
{
    Panel(640, 610, 740, 54);
    UiParagraph(286, 603, 708, notice, paper, 2, 22);
}

void DrawInventoryHud()
{
    char line[256];
    Panel(190, 674, 348, 62);
    UiIcon(44, 688, 2);
    sprintf_s(line, "화폐 %d", coins);
    UiText(70, 679, line, gold);
    sprintf_s(line, "수확 %d회", g_Life.harvests);
    UiText(214, 670, line);
    UiText(214, 692, "작은 생활의 기록", muted);
}

void DrawActionsHud()
{
    Panel(640, 674, 438, 62);
    UiText(440, 663, "스페이스  이웃과 교류 · 조사", paper);
    UiText(440, 689, "[B] 관계 일지  [E] 텃밭  [H] 휴식", guideColor);
}

void DrawControlsHud()
{
    UiText(938, 654, "[F1] 도움말   [F5] 저장", muted);
    UiText(938, 679, "[F9] 불러오기   [ESC] 닫기", muted);
    const bool recentSave =
        std::chrono::steady_clock::now() - lastSavedAt < std::chrono::seconds(3);
    UiText(938,
           703,
           recentSave ? "● 진행 상황 저장됨" : "목표를 따라 천천히 둘러보세요",
           recentSave ? guideColor : muted);
}

void DrawNavigationHud()
{
    if (LifeModal() || QuestModal() || journal || memoryView >= 0 || pendingChoice >= 0 ||
        helpOpen || confirmReset || confirmExit)
    {
        return;
    }
    NavigationGoal goal;
    if (!CurrentNavigation(goal))
    {
        return;
    }
    const auto screen = g_StylizedRenderer.Project(goal.position.x / 100, goal.position.y / 100, 0);
    const auto playerScreen = g_StylizedRenderer.Project(g_PlayerX / 100, g_PlayerY / 100, 0);
    const float dx = (screen[0] - playerScreen[0]) * 640;
    const float dy = (screen[1] - playerScreen[1]) * 360;
    const bool isClose = std::hypot(goal.position.x - g_PlayerX, goal.position.y - g_PlayerY) < 38;
    const char *horizontal = dx < -28 ? "왼쪽" : dx > 28 ? "오른쪽" : "";
    const char *vertical = dy < -28 ? "아래" : dy > 28 ? "위" : "";
    char line[128];
    sprintf_s(line,
              isClose ? "목표 근처 · 스페이스로 상호작용" : "목표 방향  %s %s",
              horizontal,
              vertical);
    Panel(640, 91, 350, 38);
    UiText(480, 97, line, isClose ? gold : guideColor, 320);
}

void DrawObjectiveBeacon()
{
    NavigationGoal goal;
    if (!CurrentNavigation(goal))
    {
        return;
    }
    const auto p = goal.position;
    const float pulse = 2 * std::sin(static_cast<float>(glfwGetTime()) * 3);
    const Color accent = gold;
    for (int side = -1; side <= 1; side += 2)
    {
        DrawBox(p.x + side * 25, p.y + pulse, 2, 9, accent);
        DrawBox(p.x + side * 19, p.y - 8 + pulse, 8, 2, accent);
        DrawBox(p.x + side * 19, p.y + 8 + pulse, 8, 2, accent);
    }
}

void DrawInteractionHint()
{
    if (tutorialStage < 8 || helpOpen || confirmReset || confirmExit || LifeModal())
    {
        return;
    }
    if (!QuestModal() && !journal && memoryView < 0 && pendingChoice < 0)
    {
        const char *hint = nullptr;

        for (auto &n : residents)
        {
            if (n.map == district && NearActor(n.name, {n.x, n.y}))
            {
                hint = "[스페이스] 안부·생활·작은 부탁";
            }
        }

        for (int q = 0; q < 7; ++q)
        {
            const auto *s = CurrentStep(q);

            if (s && s->npc < 0 && s->map == district &&
                NearActor("quest-object-" + std::to_string(q), {s->x, s->y}, 38))
            {
                hint = "[스페이스] 조사·회수·작업";
            }
        }

        if (StandingWarp() >= 0)
        {
            hint = "[스페이스] 워프스테이션으로 이동";
        }

        if (district == 0 && Near(kLifeFarm.x, kLifeFarm.y, 45))
        {
            hint = "[스페이스] 씨앗 심기·돌봄·수확";
        }
        if (district == 0 && Near(kLifeHome.x, kLifeHome.y, 45))
        {
            hint = "[스페이스] 오늘의 휴식";
        }
        if (hint)
        {
            Panel(640, 535, 380, 40);
            UiText(478, 541, hint, gold, 330);
        }
    }
}

void DrawModalHud()
{
    char line[512];
    if (confirmExit)
    {
        Panel(640, 350, 824, 292);
        UiText(266, 262, "오늘의 이야기를 여기까지 남길까요?", gold);
        UiParagraph(266,
                    310,
                    744,
                    "진행 상황을 저장한 뒤 게임을 종료합니다. 다음 실행에서 이어서 할 수 있습니다.",
                    paper,
                    2);
        UiText(266, 402, "[1] 저장하고 종료", guideColor);
        UiText(266, 447, "[2] 또는 [ESC] 계속 플레이", muted);
        return;
    }
    if (helpOpen)
    {
        Panel(640, 350, 940, 560);
        UiText(210, 123, "한 달의 이웃  /  생활 안내", gold);
        UiText(210, 167, "한 달을 살며 관계를 쌓고, 앞선 이웃의 기록을 이어가세요.", paper);
        const char *shortcuts[] = {
            "방향키 · WASD", "스페이스", "숫자 1~7", "탭", "B / N", "E / H", "F5 / F9", "F8", "F6"};
        const char *rows[] = {"이동",
                              "대화 · 조사 · 다음 이야기",
                              "대화 항목 · 선택지 · 수리 작업",
                              "의뢰 일지 · 추적할 이야기 선택",
                              "관계·생애 일지 / 다음 체류자 확인",
                              "텃밭 돌봄 / 체험집 벤치에서 휴식",
                              "저장 / 저장 기록 불러오기",
                              "백업 후 마을 전체 초기화",
                              "접속 중 생활 시간 1·10·30배속"};
        for (int i = 0; i < 9; ++i)
        {
            UiText(210, 218 + i * 35.f, shortcuts[i], gold, 180);
            UiText(410, 218 + i * 35.f, rows[i], i % 2 ? paper : textLight, 640);
        }
        UiText(210,
               568,
               "접속 중 120초가 하루입니다. 대화 중에는 멈추고, 오프라인 시간은 반영하지 않습니다.",
               guideColor);
        UiText(210, 604, "[F1] · [ESC] · [스페이스] 닫기", muted);
        return;
    }
    if (!confirmReset && DrawLifeModal())
    {
        return;
    }
    if (!confirmReset && DrawQuestOverlay())
    {
        return;
    }

    if (confirmReset)
    {
        Panel(640, 342, 960, 360);
        UiText(210, 222, "진행 상황을 초기화할까요?", gold);
        UiParagraph(210,
                    278,
                    840,
                    "모든 체류자·관계·추모와 마을의 기록을 처음부터 다시 시작합니다.",
                    paper,
                    2);
        UiText(210,
               318,
               "현재 인물만 바꾸려면 취소 후 [N]을 사용하세요. 전체 초기화 전에는 백업합니다.",
               muted);
        UiText(210, 394, "[1] 초기화하고 새로 시작", paper);
        UiText(210, 442, "[2] 또는 [이스케이프] 취소", paper);

        return;
    }

    if (journal || memoryView >= 0 || pendingChoice >= 0)
    {
        Panel(640, 342, 960, 440);

        if (journal)
        {
            UiText(185, 157, "마을 부탁 일지", gold);
            UiText(395, 157, "[1~7] 추적·기억 다시 보기    [탭] 닫기", muted);

            for (int i = 0; i < 7; ++i)
            {
                float y = 196 + i * 47.f;
                UiBox(640,
                      y,
                      904,
                      41,
                      i == tracked ? Color{.86f, .89f, .75f} : Color{.93f, .93f, .85f});
                sprintf_s(line, "%d  %s", i + 1, ResidentDisplayName(i));
                UiText(196, y + 5, line, textLight, 356);
                UiText(580, y + 5, districtNames[residents[i].map], muted, 160);
                UiText(780,
                       y + 5,
                       progress[i].stage == 3   ? "완료"
                       : progress[i].stage == 2 ? "보고하기"
                       : progress[i].stage == 1 ? "진행 중"
                                                : "수락 가능",
                       gold);
                sprintf_s(line, "%d/%d", progress[i].items, (int)quests[i].size());
                UiText(1015, y + 5, line);
            }
        }
        else if (memoryView >= 0)
        {
            UiText(196, 175, "한 달의 작은 기록", gold);
            UiText(196, 240, ResidentDisplayName(memoryView), muted);
            UiParagraph(196, 300, 860, residents[memoryView].memory, paper, 4);
            UiParagraph(196,
                        480,
                        860,
                        "[스페이스] 간직하기 · 주민에게 돌아가 선택하고 보고하세요.",
                        muted,
                        2);
        }
        else
        {
            UiText(196, 175, "이웃과 어떤 방식을 남길까요?", gold);
            for (int i = 0; i < 2; ++i)
            {
                Panel(640, 286 + i * 100.f, 864, 74);
                sprintf_s(line,
                          "[%d] %s",
                          i + 1,
                          i == 0 ? residents[pendingChoice].a : residents[pendingChoice].b);
                UiParagraph(228, 292 + i * 100.f, 800, line, paper, 2);
            }
            UiParagraph(
                210,
                486,
                840,
                "숫자로 선택하세요. 이 선택은 다음 체류자가 만나는 마을의 기록에도 남습니다.",
                muted,
                2);
        }
    }
}

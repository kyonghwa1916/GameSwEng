// Code-native pixel sprites: transparent dots and a small shared palette.
const Color ink = {.025f, .035f, .065f}, gold = {.90f, .65f, .28f}, paper = {.92f, .85f, .65f};
const Color textLight = {.90f, .92f, .90f}, muted = {.52f, .61f, .65f};
const Color dialogueColor = {.96f, .87f, .70f}, guideColor = {.42f, .82f, .94f},
            narrationColor = {.70f, .73f, .81f};

void PixelSprite(float x, float y, const char *art, int width, int height, float size, Color coat)
{
    const Color pal[] = {
        ink, coat, {.93f, .68f, .45f}, {.17f, .12f, .14f}, paper, gold, {.22f, .44f, .50f}};

    for (int row = 0; row < height; ++row)
    {
        for (int col = 0; col < width; ++col)
        {
            char c = art[row * width + col];

            if (c >= '0' && c <= '6')
            {
                DrawBox(x + (col - width / 2.f + .5f) * size,
                        y + (height - row - .5f) * size,
                        size / 2,
                        size / 2,
                        pal[c - '0']);
            }
        }
    }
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
    float step = walking ? ((int)(glutGet(GLUT_ELAPSED_TIME) / 140) % 2) * 3.f : 0;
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

struct WorldCaption
{
    float x, y;
    std::string text;
    Color color;
};

std::vector<WorldCaption> worldCaptions;

void WorldLabel(float x, float y, const char *s, Color c)
{
    worldCaptions.push_back({x, y, s, c});
}

// Render text at window resolution after all scene pixelation and tone mapping.
void DrawWorldLabels()
{
    for (const auto &label : worldCaptions)
    {
        DrawText((label.x - g_PlayerX) * 2 / kWindowWidth,
                 (label.y - g_PlayerY) * 2 / kWindowHeight,
                 label.text.c_str(),
                 label.color);
    }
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

void DrawQuestObjects();

void DrawWorld()
{
    worldCaptions.clear();
    const Color floors[] = {{.09f, .14f, .20f},
                            {.17f, .11f, .18f},
                            {.06f, .16f, .21f},
                            {.12f, .19f, .15f},
                            {.20f, .15f, .12f}};
    const Color coats[] = {{.17f, .35f, .58f},
                           {.53f, .38f, .26f},
                           {.20f, .51f, .35f},
                           {.65f, .21f, .35f},
                           {.22f, .43f, .48f},
                           {.46f, .36f, .57f},
                           {.64f, .43f, .24f}};
    DrawBox(0, 0, 610, 470, floors[district]);

    for (int y = -440; y < 460; y += 32)
    {
        for (int x = -600; x < 610; x += 48)
        {
            Color c = floors[district];
            float n = ((x / 48 + y / 32) & 1) ? .025f : 0;
            c.r += n;
            c.g += n;
            c.b += n;
            DrawBox((float)x, (float)y, 23, 15, c);

            if ((x / 48 + y / 32) % 7 == 0)
            {
                DrawBox(x + 8.f, y + 3.f, 4, 1, {.25f, .29f, .31f});
            }
        }
    }

    DrawBox(0, 0, 590, 38, {.25f, .27f, .31f});
    DrawBox(0, 0, 38, 440, {.25f, .27f, .31f});
    DrawBox(0, 32, 590, 2, paper);
    DrawBox(0, -32, 590, 2, paper);

    if (district == 0)
    {
        DrawBox(0, 12, 590, 2, ink);
        DrawBox(0, -12, 590, 2, ink);
    }

    BuildingPixels(-270, floors[district]);
    BuildingPixels(270, floors[district]);

    if (district == 0)
    {
        DrawBox(0, 258, 25, 74, ink);
        DrawBox(0, 260, 19, 70, {.37f, .34f, .27f});
        DrawBox(0, 322, 25, 22, ink);
        DrawBox(0, 322, 19, 16, paper);
        DrawBox(0, 328, 2, 6, ink);
        DrawBox(6, 322, 6, 2, ink);
    }

    if (district == 1)
    {
        DrawBox(270, 303, 110, 10, {1.4f, .22f, .55f});
    }

    if (district == 2)
    {
        DrawBox(0, -455, 610, 16, {.05f, .25f, .34f});

        for (int x = -580; x < 590; x += 45)
        {
            DrawBox((float)x, -451, 12, 2, {.17f, .46f, .50f});
        }
    }

    if (district == 3)
    {
        for (int x = -480; x <= 480; x += 160)
        {
            DrawBox((float)x, 335, 5, 13, {.23f, .14f, .10f});
            DrawBox((float)x, 351, 21, 12, {.13f, .34f, .23f});
            DrawBox((float)x, 367, 13, 6, {.25f, .48f, .29f});
        }
    }

    for (int x = -450; x <= 450; x += 150)
    {
        DrawBox((float)x, 50, 3, 18, ink);
        DrawBox((float)x, 72, 8, 8, gold);
        DrawBox((float)x, 73, 4, 5, {2, 1.5f, .6f});
        DrawBox((float)x, 82, 10, 2, ink);
    }

    const float *gx = warpX;
    const float *gy = warpY;

    for (int i = 0; i < 4; ++i)
    {
        DrawBox(gx[i], gy[i], 23, 15, ink);
        DrawBox(gx[i], gy[i], 19, 11, {.18f, .55f, .62f});
        DrawBox(gx[i], gy[i], 7, 3, paper);
        DrawBox(gx[i] + 6, gy[i] + 4, 3, 3, paper);
        WorldLabel(gx[i] - 30,
                   gy[i] + 28,
                   district == 0 ? (i == 0   ? "월영거리"
                                    : i == 1 ? "별빛골목"
                                    : i == 2 ? "백록언덕"
                                             : "안개항")
                                 : "시계광장",
                   textLight);
    }

    // Footpoint sorting preserves overlap between the player and residents.
    bool playerDrawn = false;

    for (int i = 0; i < 7; ++i)
    {
        if (residents[i].map == district)
        {
            auto &n = residents[i];

            if (!playerDrawn && g_PlayerY > n.y)
            {
                Person(g_PlayerX,
                       g_PlayerY,
                       {.70f, .22f, .28f},
                       keys['w'] || keys['a'] || keys['s'] || keys['d']);
                playerDrawn = true;
            }

            Person(n.x, n.y, coats[i]);
            WorldLabel(n.x - 65, n.y + 48, n.name, paper);
            DrawBox(n.x, n.y + 80, 12, 12, ink);
            WorldLabel(n.x - 6,
                       n.y + 75,
                       progress[i].stage == 3   ? "완"
                       : progress[i].stage == 2 ? "?"
                                                : "!",
                       progress[i].stage == 3 ? muted : gold);
        }
    }

    if (!playerDrawn && g_PlayerY > enemyY)
    {
        Person(g_PlayerX,
               g_PlayerY,
               {.70f, .22f, .28f},
               keys['w'] || keys['a'] || keys['s'] || keys['d']);
        playerDrawn = true;
    }

    for (int i = 0; i < 3; ++i)
    {

        if (enemyHp[i] > 0)
        {
            Person(enemyX[i], enemyY, {.55f, .13f, .19f});
            DrawBox(enemyX[i], enemyY + 48, 25, 4, ink);
            float hp = (std::min)(1.f, enemyHp[i] / (50 + district * 8));
            DrawBox(enemyX[i] - 23 + 23 * hp, enemyY + 48, 23 * hp, 2, {.82f, .25f, .24f});
        }
    }

    if (!playerDrawn)
    {
        Person(g_PlayerX,
               g_PlayerY,
               {.70f, .22f, .28f},
               keys['w'] || keys['a'] || keys['s'] || keys['d']);
    }

    DrawQuestObjects();

    if (attackWait > .2f)
    {
        for (int i = 0; i < 4; ++i)
        {
            DrawBox(g_PlayerX + 22 + i * 4.f, g_PlayerY + 30 - i * 8.f, 3, 5, paper);
        }
    }
}

// UI coordinates are independent of the world camera, in a 1280 x 720 canvas.
void UiBox(float x, float y, float w, float h, Color c)
{
    DrawBox(g_PlayerX + x - 640, g_PlayerY + 360 - y, w / 2, h / 2, c);
}

void UiText(float x, float y, const char *s, Color c = textLight)
{
    DrawText(x / 640 - 1, 1 - y / 360, s, c);
}

void Panel(float x, float y, float w, float h)
{
    UiBox(x + 4, y + 5, w, h, ink);
    UiBox(x, y, w, h, {.37f, .39f, .43f});
    UiBox(x, y, w - 4, h - 4, ink);
    UiBox(x, y, w - 10, h - 10, {.055f, .075f, .12f});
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

#include "QuestUi.inl"
#include "TutorialUi.inl"

void HudWorld()
{
    char line[512];
    Panel(182, 64, 332, 104);
    UiText(32, 37, "마지막 불빛", gold);
    sprintf_s(line, "레벨 %d", level);
    UiText(256, 37, line);
    UiText(32, 65, "체력");
    Meter(82, 60, 175, health / 100, {.80f, .23f, .30f});
    sprintf_s(line, "%.0f", health);
    UiText(270, 65, line);
    UiText(32, 91, "경험");
    Meter(82, 86, 175, (float)experience / (level * 60), {.26f, .61f, .65f});
    sprintf_s(line, "%d/%d", experience, level * 60);
    UiText(263, 91, line, muted);
    Panel(640, 37, 272, 50);
    sprintf_s(line, "%s  ·  %02d시", districtNames[district], (int)clockTime);
    UiText(526, 43, line, paper);
    Panel(1060, 118, 408, 212);
    UiText(874, 38, "진행 중인 이야기", gold);
    UiText(874, 67, questTitles[tracked]);
    UiText(874, 96, GoalText(tracked), paper);
    const auto *active = CurrentStep(tracked);
    UiText(874, 125, districtNames[active ? active->map : residents[tracked].map], muted);
    QuestIcon(g_PlayerX + 260, g_PlayerY + 175, tracked);
    UiText(930, 164, ItemText(tracked), paper);
    sprintf_s(
        line, "단계 %d / %d   [탭] 일지", progress[tracked].items, (int)quests[tracked].size());
    UiText(874, 207, line, muted);
    Panel(640, 620, 830, 58);
    UiText(244, 618, notice, paper);
    Panel(190, 674, 348, 62);
    UiIcon(44, 688, 2);
    sprintf_s(line, "화폐 %d", coins);
    UiText(70, 679, line, gold);
    UiIcon(214, 689, 1);
    sprintf_s(line, "장비 +%d", weapon);
    UiText(237, 670, line);
    UiText(237, 692, "[U] 강화 40", muted);
    const char *captions[] = {"공격", "범위 기술", "상호작용", "의뢰 일지"};
    const char *shortcuts[] = {"J", "Q", "스페이스", "탭"};

    for (int i = 0; i < 4; ++i)
    {
        float x = 474 + i * 104.f;
        Panel(x, 671, 94, 70);
        UiIcon(x, 676, i == 0 ? 1 : i == 1 ? 3 : 0);
        UiText(x - 31, 701, captions[i]);
        UiText(x - 30, 645, shortcuts[i], gold);

        if (i == 1)
        {
            if (level < 2)
            {
                UiText(x - 28, 675, "2레벨", muted);
            }
            else if (skillWait > 0)
            {
                sprintf_s(line, "%.1f초", skillWait);
                UiText(x - 23, 675, line, paper);
            }
        }
    }

    UiText(938, 657, "[F5] 저장   [F9] 불러오기", muted);
    UiText(938, 680, "[F8] 초기화   [R] 비   [P] 후처리", muted);
    UiText(938, 701, "방향키 이동 · 이스케이프 닫기", muted);

    if (!QuestModal() && !journal && memoryView < 0 && pendingChoice < 0)
    {
        const char *hint = nullptr;

        for (auto &n : residents)
        {
            if (n.map == district && Near(n.x, n.y))
            {
                hint = "[스페이스] 대화 항목 선택";
            }
        }

        for (int q = 0; q < 7; ++q)
        {
            const auto *s = CurrentStep(q);

            if (s && s->npc < 0 && s->map == district && Near(s->x, s->y, 38))
            {
                hint = "[스페이스] 조사·회수·작업";
            }
        }

        if (StandingWarp() >= 0)
        {
            hint = "[스페이스] 워프스테이션으로 이동";
        }

        if (hint)
        {
            Panel(640, 535, 380, 40);
            UiText(478, 541, hint, gold);
        }
    }

    if (!confirmReset && DrawQuestOverlay())
    {
        return;
    }

    if (confirmReset)
    {
        Panel(640, 342, 960, 360);
        UiText(210, 222, "진행 상황을 초기화할까요?", gold);
        UiText(210, 278, "레벨·장비·화폐·의뢰·기억·엔딩을 초기 상태로 되돌립니다.", paper);
        UiText(210, 318, "기존 저장은 별도 백업 후 새 게임으로 저장합니다.", muted);
        UiText(210, 394, "[1] 초기화하고 새로 시작", paper);
        UiText(210, 442, "[2] 또는 [이스케이프] 취소", paper);

        return;
    }

    if (journal || memoryView >= 0 || pendingChoice >= 0 || (Completed() == 7 && ending == 0))
    {
        Panel(640, 342, 960, 440);

        if (journal)
        {
            UiText(185, 157, "도시 일지", gold);
            UiText(395, 157, "[1~7] 추적·기억 다시 보기    [탭] 닫기", muted);

            for (int i = 0; i < 7; ++i)
            {
                float y = 196 + i * 47.f;
                UiBox(640,
                      y,
                      904,
                      41,
                      i == tracked ? Color{.14f, .23f, .28f} : Color{.075f, .095f, .14f});
                sprintf_s(line, "%d  %s", i + 1, residents[i].name);
                UiText(196, y + 5, line);
                UiText(580, y + 5, districtNames[residents[i].map], muted);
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
            UiText(196, 175, "기억이 돌아옵니다", gold);
            UiText(196, 240, residents[memoryView].name, muted);
            UiText(196, 300, residents[memoryView].memory, paper);
            UiText(196, 480, "[스페이스] 간직하기 · 주민에게 돌아가 선택하고 보고하세요.", muted);
        }
        else
        {
            bool finalChoice = pendingChoice < 0;
            UiText(196,
                   175,
                   finalChoice ? "마지막 불빛 — 당신의 선택" : "무엇을 지킬 수 있도록 돕겠습니까?",
                   gold);

            for (int i = 0; i < 2; ++i)
            {
                Panel(640, 286 + i * 100.f, 864, 74);
                sprintf_s(line,
                          "[%d] %s",
                          i + 1,
                          finalChoice
                              ? (i == 0 ? "과거의 약속을 따라 떠난 뒤, 훗날 돌아온다"
                                        : "이곳에서 맺은 새로운 인연 곁에 남는다")
                              : (i == 0 ? residents[pendingChoice].a : residents[pendingChoice].b));
                UiText(228, 292 + i * 100.f, line, paper);
            }

            UiText(210,
                   486,
                   finalChoice ? "어느 선택이든 성장 기록을 유지하고 탐험을 계속합니다."
                               : "숫자 키로 선택하세요. 보상: 경험치 90 · 화폐 40",
                   muted);
        }
    }
}

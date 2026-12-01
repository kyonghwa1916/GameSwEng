// Code-native pixel sprites: transparent dots and a small shared palette.
const Color ink = {.23f, .29f, .24f}, gold = {.57f, .33f, .13f}, paper = {.27f, .32f, .26f};
const Color textLight = {.25f, .30f, .26f}, muted = {.43f, .48f, .42f};
const Color dialogueColor = {.29f, .32f, .25f}, guideColor = {.22f, .43f, .37f},
            narrationColor = {.43f, .45f, .36f};
const Color worldName={1.f,.98f,.92f},worldBuilding={.68f,.91f,1.f},worldObjective={1.f,.85f,.36f};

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
    Panel(640, 37, 400, 68);
    sprintf_s(line,
              "%s · %d일차 · %02d:%02d",
              interiorMap>=0?(interiorMap==2?"내 집":interiorMap==0?"마을회관 내부":"공동부엌 내부"):districtNames[district],
              g_Life.day,
              static_cast<int>(clockTime),static_cast<int>(clockTime*60)%60);
    UiText(454, 30, line, paper, 372);
    const char *paused=ClockPauseReason();
    if(paused) sprintf_s(line,"시간 정지 · %s",paused);
    else sprintf_s(line,"시간 진행 중 · %d배속 · 하루 120초",lifeTimeScale);
    UiText(454,55,line,paused?muted:guideColor,372);
    const bool moon=clockTime<6 || clockTime>=18;
    const float a=(clockTime-(moon?(clockTime<6?-6.f:18.f):6.f))*3.14159265f/12;
    const float cx=640-92*std::cos(a),cy=138-48*std::sin(a);
    for(int y=-7;y<=7;++y) {
        const float w=std::sqrt(49.f-y*y);
        UiBox(cx,cy+y,w*2,1,moon?Color{.76f,.84f,1.f}:Color{1.f,.78f,.25f});
    }
    UiText(596, 154, moon?"달의 길":"해의 길",muted,130);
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
    if (!notice[0]) return;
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
    sprintf_s(line,"씨앗 무 %d · 호박 %d",homeEconomy.radishSeeds,homeEconomy.squashSeeds);
    UiText(70,698,line,muted,280);

}

void DrawControlsHud()
{
    UiText(1078,696,demoActive?"시연 중 · F2 메뉴":"F1 도움말 · F2 시연",muted,190);
}

void DrawMinimap()
{
    if(ClockPauseReason()) return;
    const float cx=1170,cy=592,left=1092,right=1248,top=536,bottom=648;
    Panel(cx,585,180,170);
    UiText(1090,520,"주변 지도",muted,155);
    UiBox(cx,cy,156,112,{.69f,.76f,.61f});
    const game::Vector2 player{g_PlayerX,g_PlayerY};
    auto mapRect=[&](float x,float y,float w,float h,Color color) {
        const float l=(std::max)(left,x-w/2),r=(std::min)(right,x+w/2);
        const float t=(std::max)(top,y-h/2),b=(std::min)(bottom,y+h/2);
        if(r>l && b>t) UiBox((l+r)/2,(t+b)/2,r-l,b-t,color);
    };
    // Only lightweight neighbourhood footprints and connecting roads, never world rendering.
    mapRect(cx-g_PlayerX*.04f,cy+g_PlayerY*.04f,168,3,{.88f,.84f,.68f});
    mapRect(cx-g_PlayerX*.04f,cy+g_PlayerY*.04f,3,144,{.88f,.84f,.68f});
    for(int map=0;map<5;++map) {
        const auto o=game::RegionOrigin(map);
        const float x=cx+(o.x-player.x)*.04f,y=cy-(o.y-player.y)*.04f;
        for(float side:{-1.f,1.f})
            mapRect(x+side*277.5f*.04f,y-230*.04f,405*.04f,150*.04f,{.50f,.59f,.47f});
    }
    auto dot=[&](float x,float y,Color color,float radius) {
        for(int row=-static_cast<int>(radius);row<=static_cast<int>(radius);++row)
            UiBox(x,y+row,2*std::sqrt((std::max)(0.f,radius*radius-row*row)),1,color);
    };
    auto house=[&](float x,float y) {
        UiBox(x,y+1,11,8,{.24f,.34f,.29f});
        UiBox(x,y+1,8,6,{.96f,.94f,.80f});
        for(int row=0;row<5;++row) UiBox(x,y-7+row,3+row*2,1,{.35f,.48f,.62f});
        UiBox(x,y+3,2,4,{.35f,.48f,.62f});
    };
    const auto home=game::ProjectMinimap(player,{277.5f,125});
    house(cx+home.offset.x,cy+home.offset.y);
    NavigationGoal goal;
    if(CurrentNavigation(goal)) {
        const auto mission=game::ProjectMinimap(player,goal.position);
        dot(cx+mission.offset.x,cy+mission.offset.y,{.31f,.26f,.16f},5);
        dot(cx+mission.offset.x,cy+mission.offset.y,{1.f,.69f,.22f},3.5f);
    }
    // Tiny character silhouette is always drawn last at the exact centre.
    UiBox(cx,cy+2,8,9,{.97f,.96f,.87f});
    UiBox(cx,cy+2,5,7,{.24f,.43f,.62f});
    dot(cx,cy-4,{.25f,.26f,.23f},3);
    UiBox(cx-2,cy+7,2,3,{.25f,.26f,.23f});
    UiBox(cx+2,cy+7,2,3,{.25f,.26f,.23f});
    UiText(1234,550,"N",muted,16);
    dot(1101,659,{1.f,.69f,.22f},3);
    UiText(1112,664,"목표",muted,48);
    house(1183,658);
    UiText(1196,664,"내 집",muted,54);
}

void DrawNavigationHud()
{
    if (LifeModal() || QuestModal() || journal || pendingChoice >= 0 ||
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

void DrawFacilityLabels()
{
    if(QuestModal() || LifeModal() || journal || helpOpen || confirmReset || confirmExit ||
       (tutorialStage<8 && tutorialPage>=0)) return;
    auto label=[&](game::Vector2 p,const char *text,Color color) {
        const auto screen=g_StylizedRenderer.Project(p.x/100,p.y/100,.6f);
        if(screen[0]>-.85f && screen[0]<.85f && screen[1]>-.8f && screen[1]<.8f)
            // Facility captions sit below the nearby resident's name instead of over it.
            DrawText(screen[0]-.13f,screen[1]-27.f/360,text,color,300,1,26,true);
    };
    const auto focused=FocusedInteraction();
    if(interiorMap>=0) {
        for(int i=0;i<static_cast<int>(sizeof(roomFurniture)/sizeof(roomFurniture[0]));++i) {
            const auto &f=roomFurniture[i];
            if(f.room!=interiorMap || !RoomFurnitureVisible(f) || std::string(f.mesh)!="room_bed") continue;
            if(focused.kind==InteractionKind::Furniture && focused.index==i) continue;
            label(RoomPoint(interiorMap,{f.center.x,f.center.y-f.half.y}),"침대 · [Space] 휴식",worldBuilding);
        }
        return;
    }
    for(int map:{0,1}) {
        const auto p=game::WorldPoint(map,{-277.5f,125});
        if(Near(p.x,p.y,650) && !(focused.kind==InteractionKind::Door && focused.index==map)) label(p,map==0?"마을회관 · 출입 가능":"공동부엌 · 출입 가능",worldBuilding);
    }
    if(district==0) {label({277.5f,125},"내 집 · 출입 가능",worldBuilding);label({160,125},"종묘점 · 씨앗 구매",worldBuilding);}
    if(district==1) label(game::WorldPoint(1,{-160,125}),"마을상회 · 가구 구매",worldBuilding);
    // Facility names remain discoverable; only the selected target carries an action label.
}

void DrawInteractionHint()
{
    const auto target=FocusedInteraction();
    static InteractionKind previousKind=InteractionKind::None;
    static int previousIndex=-1;static double since=0;
    if(target.kind!=previousKind || target.index!=previousIndex) {
        previousKind=target.kind;previousIndex=target.index;since=glfwGetTime();
    }
    if(target.kind==InteractionKind::None) return;
    if(glfwGetTime()-since<3) {
        Panel(640,535,520,40);
        const std::string prompt="[E / Space] "+target.label;
        UiText(396,541,prompt.c_str(),gold,490);
    }
}

void DrawModalHud()
{
    if(titleOpen) {
        UiBox(640,360,1280,720,{.90f,.93f,.83f});
        UiBox(300,360,600,720,{.20f,.34f,.29f});
        UiBox(300,610,600,220,{.28f,.43f,.32f});
        UiText(100,115,"한 달의 이웃",{1.f,.90f,.61f},440);
        UiBox(212,137,224,2,{.75f,.67f,.44f});
        UiText(100,177,"은퇴 후, 나의 속도로 살아가는 한 달",{.93f,.94f,.83f},440);
        // A small original village illustration, using the game's existing matte palette.
        for(int row=-28;row<=28;++row)
            UiBox(458,260+row,2*std::sqrt((std::max)(0.f,784.f-row*row)),1,{1.f,.86f,.51f});
        UiBox(298,477,360,28,{.65f,.66f,.45f});
        UiBox(300,407,236,126,{.84f,.80f,.60f});
        for(int row=0;row<65;++row) UiBox(300,295+row,10+row*4.3f,1,{.69f,.42f,.28f});
        UiBox(300,429,40,82,{.35f,.43f,.34f});
        for(float x:{232.f,368.f}) {
            UiBox(x,399,42,45,{.45f,.62f,.62f});
            UiBox(x,399,3,45,{.92f,.88f,.68f});
            UiBox(x,399,42,3,{.92f,.88f,.68f});
        }
        UiBox(300,537,46,94,{.80f,.76f,.55f});
        for(float x:{125.f,468.f}) {
            UiBox(x,460,9,65,{.47f,.37f,.24f});
            for(int row=-37;row<=37;++row)
                UiBox(x,386+row,2*std::sqrt((std::max)(0.f,1369.f-row*row)),1,{.38f,.56f,.35f});
        }
        UiText(100,640,"이웃을 만나고, 내 공간을 채우고, 하루를 돌보세요.",{.96f,.96f,.86f},440);
        UiText(680,130,"한 달의 이웃  /  시작하기",gold,510);
        UiText(680,176,"작은 마을에서 이어지는 나의 생활",muted,510);
        const char *options[]={"[1] 이어하기","[2] 새 게임","[3] 테스트 및 시연","[4] 종료"};
        const char *descriptions[]={titleHasSave?"저장한 날과 장소에서 계속합니다.":"불러올 수 있는 저장 기록이 없습니다.",
            "첫날부터 나의 한 달을 시작합니다.","구매 · 농사 · 집 · 밤 · 결과로 바로 이동", "게임을 종료합니다."};
        for(int i=0;i<4;++i) {
            const float y=260+i*82.f;const bool selected=titleSelection==i;
            UiBox(920,y,492,70,selected?Color{.20f,.34f,.29f}:Color{.96f,.96f,.89f});
            UiText(700,y-6,options[i],selected?Color{1.f,.90f,.61f}:i==0&&!titleHasSave?muted:paper,440);
            UiText(700,y+20,descriptions[i],selected?Color{.94f,.95f,.88f}:muted,440);
        }
        UiText(680,603,"↑ ↓ 선택 · Enter / Space 확인 · 숫자 키 바로 선택",muted,520);
        UiText(680,640,g_Audio.IsMuted()?"[F2] 시연 메뉴 · [M] 소리 꺼짐 / 다시 켜기":"[F2] 시연 메뉴 · [M] 소리 켜짐 / 음소거",guideColor,520);
        if(titleConfirmNew) {
            Panel(640,355,870,290);
            UiText(245,278,"새로운 한 달을 시작할까요?",gold,790);
            UiParagraph(245,325,790,"현재 저장은 백업한 뒤 새 게임으로 시작합니다. 취소하면 기존 기록을 이어갈 수 있습니다.",paper,2);
            UiText(245,405,"[1] 백업하고 새 게임 시작",guideColor,790);
            UiText(245,448,"[2 / ESC] 취소",muted,790);
        }
        return;
    }
    if(demoMenuOpen) {
        Panel(640,350,1060,600);
        UiText(150,105,"교수님 시연  /  원하는 장면 바로 보기",gold,970);
        UiText(150,145,demoActive?"시연 중 · 저장은 presentation 폴더에 분리됩니다. [9] 일반 진행 복귀":
            "장면을 선택하면 현재 진행을 저장하고 별도의 시연 공간으로 이동합니다.",guideColor,970);
        const char *entries[]={"[1] 마을 탐색 · 도입부 생략 / 주민 이동·대화",
            "[2] 종묘점 · 씨앗 구매 / 시연 화폐 제공",
            "[3] 내 밭 · 수확 가능한 호박 / Space로 수확",
            "[4] 마을상회 · 가구 구매 / 시연 화폐 제공",
            "[5] 완성된 내 집 · 가구 조사 / 침대에서 휴식",
            "[6] 밤의 마을 · 달·조명 / 벤치 앉기·BGM",
            "[7] 30일 결과 · 관계·수확·가구 요약",
            "[8] 현재 시연에서 다음 날로 / 농사 성장 확인",
            "[9] 시연 종료 · 시작 전 일반 진행으로 복귀"};
        for(int i=0;i<9;++i) {
            UiBox(640,185+i*39.f,984,34,i%2?Color{.90f,.91f,.81f}:Color{.94f,.94f,.86f});
            UiText(166,190+i*39.f,entries[i],i==8?gold:paper,940);
        }
        UiText(150,577,"[F2 / ESC / Space] 메뉴 닫기 · 메뉴에서는 시간 정지",muted,970);
        UiText(150,612,"시연 수치·진행은 일반 저장에 반영되지 않습니다. 게임을 재실행해도 일반 진행으로 시작합니다.",guideColor,970);
        UiText(150,640,notice,muted,970);
        return;
    }
    if(shopOpen>=0) {
        Panel(640,350,960,560);
        UiText(200,120,shopOpen==0?"마을상회 · 내 집 꾸미기":"종묘점 · 내 밭의 씨앗",gold);
        char shopLine[256];
        sprintf_s(shopLine,"보유 화폐 %d · 무 씨앗 %d · 호박 씨앗 %d · 다음 파종 %s",coins,homeEconomy.radishSeeds,homeEconomy.squashSeeds,homeEconomy.selectedCrop==0?"무":"호박");
        UiText(200,160,shopLine,paper,880);
        for(int i=0;i<(shopOpen==0?5:2);++i) {
            const auto &item=shopOpen==0?homeProducts[i]:seedProducts[i];
            sprintf_s(shopLine,"[%d] %s · %d 화폐 %s",i+1,item.name,item.price,item.bit && homeEconomy.Owns(item.bit)?"· 보유 중":"");
            UiText(200,215+i*61.f,shopLine,gold,870);
            UiText(220,239+i*61.f,item.effect,muted,840);
        }
        UiText(200,540,"가구는 구매 즉시 내 집에 배치 · 씨앗은 심을 때 1개 사용 · 구매 즉시 저장",guideColor,880);
        UiParagraph(200,574,880,notice,paper,2,22);
        UiText(200,614,"숫자 키로 구매 · Tab 파종 작물 변경 · ESC / Space 닫기",muted,880);return;
    }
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
        Panel(640, 350, 940, 600);
        UiText(210, 123, "한 달의 이웃  /  생활 안내", gold);
        UiText(210, 167, "한 달을 살며 관계를 쌓고, 앞선 이웃의 기록을 이어가세요.", paper);
        const char *shortcuts[] = {
            "방향키 · WASD", "E / Space", "숫자 1~7", "탭", "B / N", "E / H", "F5 / F9", "F8", "F6", "마우스 휠", "M / F2"};
        const char *rows[] = {"이동",
                              "대화 · 조사 · 건물 출입 · 벤치 이용",
                              "대화 항목 · 선택지 · 수리 작업",
                              "생활 시작 체크리스트 · 의뢰 목표",
                              "관계·생애 일지 / 다음 체류자 확인",
                              "선택한 대상 이용 / 근처 벤치에서 휴식",
                              "저장 / 저장 기록 불러오기",
                              "백업 후 마을 전체 초기화",
                              "접속 중 생활 시간 1·10·30배속", "화면 확대 / 축소", "소리 켜기·끄기 / 교수님 시연 메뉴"};
        for (int i = 0; i < 11; ++i)
        {
            UiText(210, 200 + i * 33.f, shortcuts[i], gold, 180);
            UiText(410, 200 + i * 33.f, rows[i], i % 2 ? paper : textLight, 640);
        }
        UiText(210,
               568,
               "미니맵: 중앙 인물은 내 위치 · 주황 점은 현재 목표 · 집 모양은 내 집 · 먼 대상은 가장자리 표시",
               guideColor);
        UiText(210, 604, "[F1] · [ESC] · [Space] 닫기   /   저장·불러오기와 조작 안내는 이 화면에서 확인", muted);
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

    if (journal || pendingChoice >= 0)
    {
        Panel(640, 350, journal?1080:960, journal?500:440);

        if (journal)
        {
            UiText(130, 145, "마을 부탁 일지", gold);
            UiText(380, 145, "[1~7] 목표 추적 · [Tab / ESC] 닫기", muted,710);
            UiText(770,185,"생활 시작 체크리스트",gold,350);
            const unsigned guideMask=LifeGuideMask();
            for(int i=0;i<6;++i) {
                const bool done=(guideMask&(1u<<i))!=0;
                sprintf_s(line,"%s %s",done?"완료":"  ·  ",lifeGuideTitles[i]);
                UiText(770,220+i*46.f,line,done?guideColor:paper,355);
                UiText(770,240+i*46.f,lifeGuideDetails[i],muted,355);
            }
            UiText(770,510,"화폐는 의뢰 보상 · 작물 수확으로 마련",muted,355);

            UiText(130, 550, tutorialStage<8?tutorialGoals[tutorialStage]:GoalText(tracked), muted, 1020);
            sprintf_s(line,"오늘: %s · 대화 %d회 · 휴식 %s · 한 달 약 60분 (활동 시간)",
                g_Life.wateredDay==g_Life.day?"텃밭 돌봄 완료":"텃밭 돌보기",g_Life.dailyContacts,
                g_Life.lastRestDay==g_Life.day?"완료":"벤치·침대에서 쉬기");
            UiText(130,580,line,muted,1020);
            for (int i = 0; i < 7; ++i)
            {
                float y = 195 + i * 46.f;
                UiBox(430,
                      y,
                      610,
                      41,
                      i == tracked ? Color{.86f, .89f, .75f} : Color{.93f, .93f, .85f});
                sprintf_s(line, "%d  %s", i + 1, ResidentDisplayName(i));
                UiText(140, y + 5, line, textLight, 260);
                UiText(405, y + 5, districtNames[residents[i].map], muted, 140);
                UiText(550,
                       y + 5,
                       progress[i].stage == 3   ? "완료"
                       : progress[i].stage == 2 ? "보고하기"
                       : progress[i].stage == 1 ? "진행 중"
                                                : "수락 가능",
                       gold);
                sprintf_s(line, "%d/%d", progress[i].items, (int)quests[i].size());
                UiText(670, y + 5, line,muted,60);
            }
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

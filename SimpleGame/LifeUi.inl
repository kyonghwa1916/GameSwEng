void DrawLifeFarm()
{
    DrawBox(0, 0, 46, 25, ink);
    DrawBox(0, 0, 42, 21, {.24f, .17f, .11f});
    const bool growing = g_Life.plantedDay >= 0;
    const bool ready = growing && g_Life.day - g_Life.plantedDay >= 3 && g_Life.waterings >= 2;
    for (int row = 0; row < 2; ++row)
    {
        for (int column = 0; column < 4; ++column)
        {
            const float x = -30 + column * 20.f, y = -10 + row * 20.f;
            DrawBox(x, y, 7, 2, {.12f, .09f, .06f});
            if (growing)
            {
                DrawBox(x, y + 5, 2, ready ? 9.f : 5.f, {.36f, .66f, .32f});
                DrawBox(x - 3, y + 7, 4, 2, {.23f, .47f, .29f});
                if (ready)
                {
                    DrawBox(x + 3, y + 12, 4, 4, gold);
                }
            }
        }
    }
    if (g_Life.wateredDay == g_Life.day)
    {
        DrawBox(39, 18, 3, 3, guideColor);
    }
}

void DrawLifeHome()
{
    DrawBox(0, -4, 44, 4, ink);
    DrawBox(-28, 8, 3, 12, {.34f, .24f, .16f});
    DrawBox(28, 8, 3, 12, {.34f, .24f, .16f});
    DrawBox(0, 12, 36, 4, {.62f, .43f, .24f});
    DrawBox(0, 24, 36, 3, {.48f, .34f, .21f});
    DrawBox(0, 34, 36, 3, {.48f, .34f, .21f});
}

bool DrawLifeModal()
{
    char line[1024];
    if(InvitationOffered()) {
        const auto &s=homeEconomy.month;
        Panel(640,400,980,360);
        const auto title=g_Life.ResidentName(s.host)+" 님이 보낸 초대";
        UiText(195,268,title.c_str(),gold,880);
        UiParagraph(195,325,880,visitScenes[s.host].letter,dialogueColor,3);
        sprintf_s(line,"%d일차부터 · %s · 이달이 가기 전에",s.meetingDay,districtNames[residents[s.host].map]);
        UiText(195,435,line,guideColor,880);
        UiText(195,524,"[1] 좋아요, 만나러 갈게요       [2] 이번에는 쉬고 싶어요",paper,880);
        return true;
    }
    if(greetingResident>=0) {
        Panel(640,574,1056,174);
        UiText(144,523,g_Life.ResidentName(greetingResident).c_str(),gold,880);
        UiParagraph(144,563,976,greetingLine,dialogueColor,2);
        UiText(144,635,"[E / Space] 인사를 마치고 걷기",muted,900);
        return true;
    }
    if (nextCharacterPrompt)
    {
        Panel(640, 350, 940, 400);
        UiText(210, 216, "10년 뒤, 다음 체류자를 맞을까요?", gold);
        UiParagraph(210,
                    270,
                    850,
                    "현재 인물의 정착·귀환과 선택은 생애 일지에 보관합니다. 주민과 이전 인물은 "
                    "나이가 들고, 수명에 도달하면 노환으로 세상을 떠납니다.",
                    paper,
                    3);
        UiParagraph(210,
                    370,
                    850,
                    "새 인물과의 개인적 친밀도는 새로 쌓습니다. 공동 작업·남긴 기록·추모는 마을에 "
                    "남습니다.",
                    guideColor,
                    2);
        UiText(210, 460, "[1] 기록을 이어 다음 체류자 맞이", paper);
        UiText(210, 505, "[2] · [ESC] 현재 인물로 돌아가기", muted);
        return true;
    }
    if (g_Life.callPending)
    {
        Panel(640, 350, 1000, 570);
        UiText(180, 115, "한 달의 기록  /  근황 전화", gold);
        UiParagraph(
            180,
            160,
            920,
            "한 달 살아 보니 어땠어? 남을 마음이 생겼든 돌아오고 싶든, 네가 보낸 시간을 듣고 싶어.",
            dialogueColor,
            2);
        sprintf_s(line,
                  "체류자 %d · %d세 · %d일차     적응도 %d / 100 · 안정된 생활 %d일",
                  g_Life.activeId,
                  g_Life.Age(),
                  g_Life.day,
                  g_Life.adaptation,
                  g_Life.stableDays);
        UiParagraph(180, 215, 920, line, guideColor, 2);
        const char *statLabels[]={"이웃과 나눈 교류","직접 기른 수확","내 집에 배치한 가구"};
        const int statValues[]={g_Life.totalContacts,g_Life.harvests,homeEconomy.FurnitureCount()};
        for(int i=0;i<3;++i) {
            const float x=180+i*310.f;
            UiBox(x+145,290,286,94,{.88f,.90f,.79f});
            UiText(x+16,272,statLabels[i],muted,258);
            sprintf_s(line,"%d%s",statValues[i],i==2?" / 5종":"회");
            UiText(x+16,313,line,gold,258);
        }
        int requests=0;for(const auto &entry:progress) if(entry.stage==3) ++requests;
        sprintf_s(line,"마을 관계 %d · 부탁 %d / 7 · 화폐 %d · 마을에서 함께한 식사 %d회",g_Life.CommunityScore(),requests,coins,homeEconomy.mealsServed);
        UiText(180,357,line,guideColor,920);
        UiParagraph(180,389,920,MonthCallMemory().c_str(),dialogueColor,3,22);
        UiParagraph(180,
                    459,
                    920,
                    g_Life.outcome == game::StayOutcome::Settled
                        ? "나는 여기서 조금 더 살아 보려고 해. 내 속도를 알아 가고, 이름을 부를 "
                          "이웃도 생겼어."
                    : g_Life.outcome == game::StayOutcome::Deceased
                        ? "한 사람의 생애가 마무리되었습니다. 함께한 일과 선택은 다음 이웃의 "
                          "기록으로 이어집니다."
                        : "이번에는 돌아가려고 해. 잘못된 한 달은 아니었어. 함께한 일과 사람들의 "
                          "이름은 남기고 갈게.",
                    paper,
                    2);
        sprintf_s(line,
                  "결과  %s   ·   정착 기준: 적응도 60 이상, 연속 7일 유지",
                  game::OutcomeName(g_Life.outcome));
        UiText(180, 516, line, gold, 920);
        UiText(180,
               542,
               g_Life.outcome == game::StayOutcome::Settled ? "[1] 현재 인물로 계속 생활"
                                                            : "[1] 남긴 기록 돌아보기",
               paper);
        UiText(180, 581, "[2] 10년 뒤 다음 체류자 맞이    ·    [T]로 이 결과를 다시 확인할 수 있습니다", guideColor,920);
        return true;
    }
    if (lifeJournalOpen)
    {
        Panel(640, 350, 1000, 580);
        UiText(180, 108, "한 달의 이웃  /  관계와 생애 일지", gold);
        UiText(180,
               147,
               "[1] 지금의 관계    [2] 이전 체류자    [3] 추모 기록    [4] 집·생활 동선",
               guideColor);
        sprintf_s(line,
                  "%d년 · 체류자 %d · %d일차 · %d세 · %s · 적응도 %d",
                  g_Life.year,
                  g_Life.activeId,
                  g_Life.day,
                  g_Life.Age(),
                  game::OutcomeName(g_Life.outcome),
                  g_Life.adaptation);
        UiText(180, 187, line, paper, 920);
        if (lifeJournalTab == 0)
        {
            UiText(180, 230, "이웃 · 나이", muted, 320);
            UiText(550, 230, "호감", muted);
            UiText(690, 230, "신뢰", muted);
            UiText(830, 230, "친숙함", muted);
            UiText(1000, 230, "관계", muted);
            for (int i = 0; i < 7; ++i)
            {
                const float y = 271 + i * 37.f;
                UiBox(640,
                      y - 5,
                      932,
                      32,
                      i % 2 ? Color{.90f, .91f, .81f} : Color{.94f, .94f, .86f});
                sprintf_s(line, "%s · %d세", g_Life.ResidentName(i).c_str(), g_Life.ResidentAge(i));
                UiText(180, y, line, paper, 340);
                sprintf_s(line, "%d", g_Life.bonds[i].affinity);
                UiText(550, y, line);
                sprintf_s(line, "%d", g_Life.bonds[i].trust);
                UiText(690, y, line);
                sprintf_s(line, "%d", g_Life.bonds[i].familiarity);
                UiText(830, y, line);
                sprintf_s(line, "%d", g_Life.BondScore(i));
                UiText(1000, y, line, gold);
            }
        }
        else if (lifeJournalTab == 1)
        {
            UiText(180, 232, "이전의 정착·귀환은 사망 뒤에도 지워지지 않습니다.", muted);
            if (g_Life.characters.empty())
            {
                UiParagraph(180,
                            302,
                            920,
                            "아직 이전 체류자는 없습니다. 이번 한 달부터 마을의 역사가 시작됩니다.",
                            paper);
            }
            const std::size_t first =
                g_Life.characters.size() > 7 ? g_Life.characters.size() - 7 : 0;
            for (std::size_t i = first; i < g_Life.characters.size(); ++i)
            {
                const auto &record = g_Life.characters[i];
                sprintf_s(line,
                          "체류자 %d · %d년 도착 · %s · 적응도 %d · %s",
                          record.id,
                          record.arrivalYear,
                          game::OutcomeName(record.outcome),
                          record.adaptation,
                          record.deathYear < 0 ? "생존" : "노환으로 별세");
                UiText(180, 279 + (i - first) * 36.f, line, paper, 920);
            }
        }
        else if (lifeJournalTab == 2)
        {
            UiText(180, 232, "먼저 떠난 이웃의 일과 관계는 마을에 남습니다.", muted);
            if (g_Life.memorials.empty())
            {
                UiParagraph(180,
                            302,
                            920,
                            "아직 추모할 주민은 없습니다. 한 달 안에 급격하게 늙지 않으며, 세대가 "
                            "지나면 생애가 마무리됩니다.",
                            paper);
            }
            const std::size_t first = g_Life.memorials.size() > 7 ? g_Life.memorials.size() - 7 : 0;
            for (std::size_t i = first; i < g_Life.memorials.size(); ++i)
            {
                const auto &record = g_Life.memorials[i];
                const auto &definition = game::ResidentDefinitions()[record.resident];
                sprintf_s(line,
                          "%s · %d~%d년 · 노환 · 생전 관계 %d",
                          record.generation == 0 ? definition.name : definition.successor,
                          record.birthYear,
                          record.deathYear,
                          record.bondAtDeath);
                UiText(180, 279 + (i - first) * 36.f, line, paper, 920);
            }
        }
        else
        {
            sprintf_s(line,
                      "현재 %02d:%02d · 오전 일터 / 낮 마당 / 오후 산책 / 저녁 귀가",
                      static_cast<int>(clockTime),
                      static_cast<int>(clockTime * 60) % 60);
            UiText(180, 232, line, muted, 920);
            for (int i = 0; i < 7; ++i)
            {
                const auto p = ActorPosition(residents[i].name, {residents[i].x, residents[i].y});
                const float y = 274 + i * 39.f;
                sprintf_s(line,
                          "%s · %s%s",
                          g_Life.ResidentName(i).c_str(),
                          ResidentActivity(i),
                          npcWalking[i] ? " · 걷는 중" : "");
                UiText(180, y, line, paper, 920);
                sprintf_s(line, "%s · 현재 위치 %.0f, %.0f", residentHomes[i].address, p.x, p.y);
                UiText(200, y + 18, line, guideColor, 900);
            }
        }
        UiText(180,
               622,
               g_Life.outcome == game::StayOutcome::Visiting
                   ? "[B] · [ESC] 닫기    관계 변화 이유는 세계 모니터링에서도 볼 수 있습니다."
                   : "[B] · [ESC] 닫기    [N] 다음 체류자 맞이",
               muted,
               920);
        return true;
    }
    if (socialNpc >= 0)
    {
        Panel(640, 350, 1000, 520);
        const int i = socialNpc;
        if(i==1 || i==2) UiText(180,555,i==1?"[5] 종묘점 씨앗 구매":"[5] 상회 가구 구매",gold,920);
        UiText(180, 148, ResidentDisplayName(i), gold, 920);
        sprintf_s(line,
                  "%d세 · 호감 %d · 신뢰 %d · 친숙함 %d   /   %s",
                  g_Life.ResidentAge(i),
                  g_Life.bonds[i].affinity,
                  g_Life.bonds[i].trust,
                  g_Life.bonds[i].familiarity,
                  game::ResidentDefinitions()[i].preference);
        UiText(180, 190, line, guideColor, 920);
        UiParagraph(180,
                    235,
                    920,
                    g_Life.BondScore(i) >= 40
                        ? "이제는 함께 배운 일이 많네요. 오늘은 당신의 이야기를 먼저 듣고 싶어요."
                        : residents[i].task,
                    dialogueColor,
                    2);
        UiParagraph(180, 305, 920, g_Life.LegacyLine(i).c_str(), muted, 2);
        const char *options[] = {"안부를 나눈다",
                                 "생활 이야기를 듣는다",
                                 "수확 이야기를 나눈다",
                                 "작은 부탁·진행 중인 일 이야기"};
        for (int option = 0; option < 4; ++option)
        {
            sprintf_s(line,
                      "[%d] %s%s",
                      option + 1,
                      options[option],
                      option < 3 && (g_Life.bonds[i].dailyMask & (1 << option)) ? " · 오늘 기록됨"
                                                                                : "");
            UiText(180, 394 + option * 39.f, line, option == 3 ? paper : textLight, 920);
        }
        UiText(180,
               578,
               "같은 교류의 반복 보상은 하루 한 번입니다.  [ESC] · [스페이스] 닫기",
               muted,
               920);
        return true;
    }
    return false;
}

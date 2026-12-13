// Game-specific projection. All game/scene reads happen on the game thread.
int g_ObservedMonsters[5] = {-1, -1, -1, -1, -1};
double g_TownObservationTime[5] = {-1, -1, -1, -1, -1};

std::string MonitorNpcId(int index)
{
    return "npc-" + std::to_string(index);
}

std::string MonitorMonsterId(int index)
{
    return "town-" + std::to_string(district) + "-monster-" + std::to_string(index);
}

void ResetMonitorObservations()
{
    for (int map = 0; map < 5; ++map)
    {
        g_ObservedMonsters[map] = -1;
        g_TownObservationTime[map] = -1;
    }
}

void RefreshMonitoring(bool force)
{
    if (!g_SceneInitialized)
    {
        return;
    }
    using Clock = std::chrono::steady_clock;
    static auto previous = Clock::now();
    const auto now = Clock::now();
    if (!force && now - previous < std::chrono::milliseconds(500))
    {
        return;
    }
    previous = now;

    game::MonitorSnapshot snapshot;
    snapshot.currentTown = district;
    snapshot.lifeJson = g_Life.ToJson();
    snapshot.mealCrop = homeEconomy.mealCrop;
    snapshot.mealDay = homeEconomy.mealDay;
    snapshot.mealsServed = homeEconomy.mealsServed;
    snapshot.mealReady = homeEconomy.MealReady(g_Life.day);
    snapshot.title = titleOpen;
    snapshot.presentation = demoActive;
    snapshot.interior = interiorMap;
    snapshot.focus = FocusedInteraction().label;
    snapshot.socialMode = true;
    snapshot.timeScale = lifeTimeScale;
    snapshot.cameraZoom = g_StylizedRenderer.ZoomState().current;
    snapshot.cameraTargetZoom = g_StylizedRenderer.ZoomState().target;
    snapshot.playerLevel = level;
    snapshot.playerExperience = experience;
    snapshot.playerCoins = coins;
    snapshot.playerWeapon = weapon;
    snapshot.completedQuests = Completed();
    snapshot.ending = ending;
    snapshot.playerHealth = health;
    snapshot.playerX = g_PlayerX;
    snapshot.playerY = g_PlayerY;
    snapshot.gameHour = clockTime;
    snapshot.tutorialStage = tutorialStage;
    snapshot.tutorialPage = tutorialPage;
    snapshot.journalOpen = journal;
    snapshot.modalOpen =
        LifeModal() || QuestModal() || tutorialPage >= 0 || pendingChoice >= 0;
    snapshot.resetPending = confirmReset;
    snapshot.helpOpen = helpOpen;
    snapshot.exitPending = confirmExit;
    NavigationGoal navigation;
    snapshot.hasNavigation = CurrentNavigation(navigation);
    if (snapshot.hasNavigation)
    {
        snapshot.destinationTown = navigation.map;
        snapshot.targetX = navigation.position.x;
        snapshot.targetY = navigation.position.y;
        snapshot.navigationLabel = navigation.label;
    }
    snapshot.notice = notice;
    if(titleOpen) {
        snapshot.objective="한 달의 이웃 · 시작 화면";
        if (!titleConfirmNew && !titleSettings) snapshot.options={"start_supper_demo · 별도 공간에서 첫 수확 체험"};
    } else if(shopOpen>=0) {
        snapshot.speaker=shopOpen==0?"마을상회":"종묘점";
        snapshot.objective="숫자 키로 구매 · ESC 닫기";
        snapshot.dialogue="보유 화폐 "+std::to_string(coins);
        for(int i=0;i<(shopOpen==0?5:2);++i) {
            const auto &item=shopOpen==0?homeProducts[i]:seedProducts[i];
            snapshot.options.push_back(std::string(item.name)+" · "+std::to_string(item.price)+" 화폐");
        }
    }
    else if (InvitationOffered())
    {
        const auto &s=homeEconomy.month;
        snapshot.speaker=g_Life.ResidentName(s.host);
        snapshot.objective=std::to_string(s.meetingDay)+"일차부터 · "+districtNames[residents[s.host].map];
        snapshot.dialogue=visitScenes[s.host].letter;
        snapshot.options={"좋아요, 만나러 갈게요","이번에는 쉬고 싶어요"};
    }
    else if (nextCharacterPrompt)
    {
        snapshot.objective = "10년 뒤의 새 체류자를 맞을지 확인";
        snapshot.dialogue =
            "이전 인물의 정착·귀환·선택과 추모는 마을에 남습니다. 개인적 관계는 새로 시작합니다.";
        snapshot.options = {"기록을 이어 다음 체류자 맞이", "현재 인물로 돌아가기"};
    }
    else if (g_Life.callPending)
    {
        snapshot.speaker = "예전 직장 동료의 전화";
        snapshot.dialogue = std::string("이번 체류의 결과: ") + game::OutcomeName(g_Life.outcome)+"\n"+MonthCallMemory();
        snapshot.options = {g_Life.outcome == game::StayOutcome::Settled ? "현재 인물로 계속 생활"
                                                                         : "남긴 기록 돌아보기",
                            "다음 체류자 확인"};
    }
    else if (greetingResident >= 0)
    {
        snapshot.speaker=g_Life.ResidentName(greetingResident);
        snapshot.dialogue=greetingLine;
        snapshot.options={"인사를 마치고 걷기"};
    }
    else if (socialNpc >= 0)
    {
        snapshot.speaker = ResidentDisplayName(socialNpc);
        snapshot.dialogue =
            std::string(residents[socialNpc].task) + "\n" + g_Life.LegacyLine(socialNpc);
        snapshot.options = {"안부를 나눈다",
                            "생활 이야기를 듣는다",
                            "수확 이야기를 나눈다",
                            "작은 부탁·진행 중인 일 이야기"};
    }
    else if (lifeJournalOpen)
    {
        snapshot.objective = lifeJournalTab == 3 ? "주민의 집과 생활 동선" : "관계와 생애 일지";
        snapshot.options = {"지금의 관계", "이전 체류자", "추모 기록"};
    }
    else if (tutorialStage < 8)
    {
        snapshot.objective = tutorialGoals[tutorialStage];
        if (tutorialPage >= 0 &&
            tutorialPage < static_cast<int>(tutorialScenes[tutorialStage].size()))
        {
            const auto &line = tutorialScenes[tutorialStage][tutorialPage];
            snapshot.speaker = line.speaker;
            snapshot.dialogue = std::string(line.first) + "\n" + line.second;
        }
    }
    else if (talkNpc >= 0)
    {
        snapshot.speaker = ResidentDisplayName(talkNpc);
        for (int q : talkOptions)
        {
            snapshot.options.push_back(std::string(questTitles[q]) + " · " + GoalText(q));
        }
    }
    else if (acceptedQuest >= 0)
    {
        snapshot.objective = GoalText(acceptedQuest);
        snapshot.dialogue =
            std::string(questTitles[acceptedQuest]) + "\n" + ItemText(acceptedQuest);
    }
    else if (readQuest >= 0)
    {
        snapshot.speaker =
            readSnapshot.npc >= 0 ? ResidentDisplayName(readSnapshot.npc) : "조사 결과";
        snapshot.objective = CurrentStoryText(readSnapshot.goal);
        snapshot.dialogue = CurrentStoryText(readSnapshot.reply);
    }
    else if (repairing)
    {
        snapshot.objective = "전선 연결 → 전구 끼우기 → 점등";
        snapshot.options = {"전구 끼우기", "전선 연결", "점등"};
    }
    else if (pendingChoice >= 0)
    {
        snapshot.options = {residents[pendingChoice].a, residents[pendingChoice].b};
    }
    const int tutorialNpc = tutorialPage < 0                           ? -1
                            : tutorialStage == 2 || tutorialStage == 5 ? 0
                            : tutorialStage == 3                       ? 1
                            : tutorialStage == 7                       ? 2
                                                                       : -1;
    const char *dispositions[] = {"공동 작업과 첫 인사",
                                  "소량 나눔과 식탁",
                                  "도구와 들녘의 일",
                                  "과수원의 관찰",
                                  "텃밭과 휴식"};

    for (int i = 0; i < 3; ++i)
    {
        game::MonitorMonster monster;
        monster.id = MonitorMonsterId(i);
        monster.health = (std::max)(0.f, enemyHp[i]);
        monster.respawnSeconds = (std::max)(0.f, respawn[i]);
        const auto position = ActorPosition("enemy-" + std::to_string(i), {enemyX[i], enemyY});
        monster.x = position.x;
        monster.y = position.y;
        const game::Actor *actor = g_Scene.Find("enemy-" + std::to_string(i));
        monster.enabled = actor && actor->IsActive() && actor->IsVisible();
        snapshot.monsters.push_back(monster);
    }
    int living = 0;
    for (const auto &monster : snapshot.monsters)
    {
        if (monster.health > 0 && monster.enabled)
        {
            ++living;
        }
    }
    g_ObservedMonsters[district] = living;
    g_TownObservationTime[district] = g_WorldMonitor.ElapsedSeconds();

    for (int map = 0; map < 5; ++map)
    {
        game::MonitorTown town;
        town.id = map;
        town.name = districtNames[map];
        town.disposition = dispositions[map];
        town.loaded = true;
        town.monsterCount = g_ObservedMonsters[map];
        town.monsterCapacity = town.monsterCount >= 0 ? 3 : -1;
        town.observedAt = g_TownObservationTime[map];

        for (int i = 0; i < 7; ++i)
        {
            if (residents[i].map != map)
            {
                continue;
            }
            game::MonitorNpc npc;
            npc.id = MonitorNpcId(i);
            npc.name = ResidentDisplayName(i);
            npc.personId = g_Life.PersonId(i);
            npc.homeAddress = residentHomes[i].address;
            const auto porch = game::WorldPoint(residents[i].map, ResidentPorch(i));
            npc.homeX = porch.x;
            npc.homeY = porch.y;
            npc.activity = ResidentActivity(i);
            npc.moving = npcWalking[i];
            npc.atHome = residentRoutines[i].atHome;
            const auto destination =
                game::WorldPoint(residents[i].map, residentRoutines[i].destination);
            npc.destinationX = destination.x;
            npc.destinationY = destination.y;
            npc.age = g_Life.ResidentAge(i);
            npc.generation = g_Life.residents[i].generation;
            npc.alive = 1;
            npc.affinity = g_Life.bonds[i].affinity;
            npc.trust = g_Life.bonds[i].trust;
            npc.familiarity = g_Life.bonds[i].familiarity;
            npc.relationship = g_Life.BondScore(i);
            town.relationshipScore += npc.relationship;
            if (npc.familiarity > 0)
            {
                ++town.knownPeople;
            }
            npc.townId = map;
            const auto position =
                ActorPosition(residents[i].name, {residents[i].x, residents[i].y});
            npc.x = position.x;
            npc.y = position.y;
            const game::Actor *actor = g_Scene.Find(residents[i].name);
            npc.actorPresent = actor != nullptr;
            npc.enabled = actor && actor->IsActive();
            const auto screen = g_StylizedRenderer.Project(position.x / 100, position.y / 100, .5f);
            npc.visible = actor && actor->IsVisible() && std::abs(screen[0]) < 1.1f &&
                          std::abs(screen[1]) < 1.2f;
            npc.questStage = progress[i].stage;
            npc.questTitle = questTitles[i];
            npc.questGoal = GoalText(i);
            npc.questDone = progress[i].items;
            npc.questTotal = static_cast<int>(quests[i].size());
            npc.choice = progress[i].choice;
            npc.status = !npc.actorPresent ? "액터 없음"
                         : !npc.enabled    ? "비활성"
                         : socialNpc == i || talkNpc == i || tutorialNpc == i ||
                                 (readQuest >= 0 && readSnapshot.npc == i)
                             ? "대화 중"
                         : progress[i].stage == 3 ? "의뢰 완료"
                         : progress[i].stage == 2 ? "보고 대기"
                         : progress[i].stage == 1 ? "의뢰 진행 중"
                                                  : "의뢰 수락 가능";
            if (npc.actorPresent)
            {
                ++town.npcCount;
            }
            if (npc.enabled)
            {
                ++town.enabledNpcCount;
            }
            if (progress[i].stage == 3)
            {
                ++town.completedQuests;
            }
            snapshot.npcs.push_back(std::move(npc));
        }
        if (town.npcCount > 0)
        {
            town.relationshipScore /= town.npcCount;
        }
        snapshot.towns.push_back(std::move(town));
    }

    g_WorldMonitor.Publish(snapshot);
}

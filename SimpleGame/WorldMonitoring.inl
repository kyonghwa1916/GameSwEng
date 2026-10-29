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
    snapshot.playerLevel = level;
    snapshot.playerHealth = health;
    snapshot.playerX = g_PlayerX;
    snapshot.playerY = g_PlayerY;
    snapshot.gameHour = clockTime;
    const int tutorialNpc = tutorialPage < 0                           ? -1
                            : tutorialStage == 2 || tutorialStage == 5 ? 0
                            : tutorialStage == 3                       ? 1
                            : tutorialStage == 7                       ? 2
                                                                       : -1;
    const char *dispositions[] = {
        "선량한 생활마을", "문화·상업마을", "항구·거래마을", "기록·주거마을", "선량한 생활마을"};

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
        monster.enabled = actor && actor->IsActive();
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
        town.loaded = map == district;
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
            npc.name = residents[i].name;
            npc.townId = map;
            const auto position =
                ActorPosition(residents[i].name, {residents[i].x, residents[i].y});
            npc.x = position.x;
            npc.y = position.y;
            const game::Actor *actor = g_Scene.Find(residents[i].name);
            npc.actorPresent = actor != nullptr;
            npc.enabled = actor && actor->IsActive();
            npc.visible = actor && actor->IsVisible();
            npc.questStage = progress[i].stage;
            npc.questDone = progress[i].items;
            npc.questTotal = static_cast<int>(quests[i].size());
            npc.choice = progress[i].choice;
            npc.status =
                !npc.actorPresent ? "액터 없음"
                : !npc.enabled    ? "비활성"
                : talkNpc == i || tutorialNpc == i || (readQuest >= 0 && readSnapshot.npc == i)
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
        snapshot.towns.push_back(std::move(town));
    }

    g_WorldMonitor.Publish(snapshot);
}

const game::Vector2 kLifeFarm{-95, -90};
const game::Vector2 kLifeHome{95, -90};

void FlushLifeMemories()
{
    for (const auto &memory : g_Life.memories)
    {
        if (memory.id <= lastPublishedLifeMemory)
        {
            continue;
        }
        game::WorldEventType type = game::WorldEventType::Relationship;
        if (memory.kind == "day")
        {
            type = game::WorldEventType::LifeDay;
        }
        else if (memory.kind == "natural_death" || memory.kind == "character_death")
        {
            type = game::WorldEventType::NaturalDeath;
        }
        else if (memory.kind == "succession")
        {
            type = game::WorldEventType::Succession;
        }
        else if (memory.kind == "stay_result")
        {
            type = game::WorldEventType::StayResult;
        }
        else if (memory.kind == "arrival")
        {
            type = game::WorldEventType::CharacterTransition;
        }
        std::string target = memory.resident >= 0 ? g_Life.PersonId(memory.resident) : "";
        if (memory.kind == "natural_death")
        {
            for (auto person = g_Life.memorials.rbegin(); person != g_Life.memorials.rend();
                 ++person)
            {
                if (person->resident == memory.resident)
                {
                    target = "resident-" + std::to_string(person->resident) + "-person-" +
                             std::to_string(person->generation);
                    break;
                }
            }
        }
        g_WorldMonitor.Record(type,
                              memory.resident >= 0 ? residents[memory.resident].map : district,
                              memory.text,
                              "character-" + std::to_string(memory.character),
                              target);
        lastPublishedLifeMemory = memory.id;
    }
}

void ShowLifeMessage(const std::string &message, bool changed)
{
    if (changed)
    {
        FlushLifeMemories();
        SaveWorld();
    }
    std::size_t count = (std::min)(message.size(), sizeof(notice) - 1);
    while (count < message.size() && count > 0 &&
           (static_cast<unsigned char>(message[count]) & 0xc0) == 0x80)
    {
        --count;
    }
    std::copy(message.begin(), message.begin() + count, notice);
    notice[count] = '\0';
    RefreshMonitoring(true);
}

bool LifeFarmAction()
{
    std::string message;
    if (district != 0 || !Near(kLifeFarm.x, kLifeFarm.y, 45))
    {
        sprintf_s(notice, "마을마당의 작은 텃밭 곁에서 [스페이스] 또는 [E]를 누르세요.");
        return false;
    }
    const int before = g_Life.harvests;
    const bool changed = g_Life.TendFarm(message);
    if (g_Life.harvests > before)
    {
        coins += 5;
    }
    ShowLifeMessage(message, changed);
    return changed;
}

bool LifeRestAction()
{
    std::string message;
    if (district != 0 || !Near(kLifeHome.x, kLifeHome.y, 45))
    {
        sprintf_s(notice, "마을마당 오른쪽의 체험집 벤치에서 [스페이스] 또는 [H]로 쉬세요.");
        return false;
    }
    const bool changed = g_Life.Rest(message);
    if (changed)
    {
        health = 100;
    }
    ShowLifeMessage(message, changed);
    return changed;
}

bool TryLifeInteract()
{
    if (district == 0 && Near(kLifeFarm.x, kLifeFarm.y, 45))
    {
        LifeFarmAction();
        return true;
    }
    if (district == 0 && Near(kLifeHome.x, kLifeHome.y, 45))
    {
        LifeRestAction();
        return true;
    }
    for (int i = 0; i < 7; ++i)
    {
        if (residents[i].map == district &&
            NearActor(residents[i].name, {residents[i].x, residents[i].y}))
        {
            socialNpc = i;
            std::fill(std::begin(keys), std::end(keys), false);
            return true;
        }
    }
    return TryResidentHome();
}

void StartNextStay()
{
    std::string message;
    if (!g_Life.NextCharacter(message))
    {
        ShowLifeMessage(message, false);
        return;
    }
    ClearQuestModal();
    for (auto &entry : progress)
    {
        entry = Progress{};
    }
    district = tracked = experience = coins = weapon = ending = 0;
    level = 1;
    health = 100;
    g_PlayerX = g_PlayerY = 0;
    tutorialStage = 8;
    tutorialPage = -1;
    pendingChoice = memoryView = socialNpc = -1;
    journal = nextCharacterPrompt = false;
    lifeJournalOpen = true;
    lifeJournalTab = 1;
    lifeTimeScale = 1;
    clockTime = 8;
    ResetResidentRoutines();
    std::fill(std::begin(keys), std::end(keys), false);
    ResetMonitorObservations();
    g_WorldMonitor.ResetTracking(
        "10년 뒤의 새 체류자 관측을 시작합니다. 마을 생애 기록은 보존됩니다.");
    g_Scene.Update(0);
    ShowLifeMessage(message, true);
}

bool HandleLifeInput(unsigned char key)
{
    if (nextCharacterPrompt)
    {
        if (key == '1')
        {
            StartNextStay();
        }
        else if (key == '2' || key == 27)
        {
            nextCharacterPrompt = false;
        }
        return true;
    }
    if (lifeJournalOpen)
    {
        if (key >= '1' && key <= '4')
        {
            lifeJournalTab = key - '1';
        }
        else if (key == 'b' || key == 27 || key == ' ')
        {
            lifeJournalOpen = false;
        }
        else if (key == 'n' && g_Life.outcome != game::StayOutcome::Visiting)
        {
            lifeJournalOpen = false;
            nextCharacterPrompt = true;
        }
        return true;
    }
    if (g_Life.callPending)
    {
        if (key == '1')
        {
            g_Life.callPending = false;
            if (g_Life.outcome != game::StayOutcome::Settled)
            {
                lifeJournalOpen = true;
                lifeJournalTab = 1;
            }
            SaveWorld();
        }
        else if (key == '2')
        {
            nextCharacterPrompt = true;
        }
        return true;
    }
    if (socialNpc >= 0)
    {
        if (key == 27 || key == ' ')
        {
            socialNpc = -1;
        }
        else if (key >= '1' && key <= '3')
        {
            std::string message;
            const bool changed =
                g_Life.Socialize(socialNpc, static_cast<game::SocialAction>(key - '1'), message);
            ShowLifeMessage(message, changed);
        }
        else if (key == '4')
        {
            socialNpc = -1;
            QuestInteract();
        }
        return true;
    }
    if (tutorialStage >= 8 && !QuestModal() && !journal && memoryView < 0 && pendingChoice < 0)
    {
        if (key == 'b')
        {
            lifeJournalOpen = true;
            lifeJournalTab = 0;
            return true;
        }
        if (key == 'n')
        {
            if (g_Life.outcome != game::StayOutcome::Visiting)
            {
                nextCharacterPrompt = true;
            }
            else
            {
                sprintf_s(
                    notice,
                    "현재 인물의 한 달을 먼저 살아 보세요. 30일 뒤 전화로 결과를 확인합니다.");
            }
            return true;
        }
        if (key == 't')
        {
            if (g_Life.outcome != game::StayOutcome::Visiting)
            {
                g_Life.callPending = true;
            }
            else
            {
                sprintf_s(
                    notice, "%d일차입니다. 30일이 끝나면 근황을 묻는 전화가 옵니다.", g_Life.day);
            }
            return true;
        }
        if (g_Life.outcome == game::StayOutcome::Returned ||
            g_Life.outcome == game::StayOutcome::Deceased)
        {
            if (key != 27)
            {
                g_Life.callPending = true;
                return true;
            }
        }
        if (key == 'e')
        {
            LifeFarmAction();
            return true;
        }
        if (key == 'h')
        {
            LifeRestAction();
            return true;
        }
    }
    return false;
}

void TickLife(double dt)
{
    const bool changed = g_Life.Advance(dt * lifeTimeScale);
    clockTime = 8 + static_cast<float>(g_Life.daySeconds / game::SecondsPerLifeDay) * 16;
    if (changed)
    {
        FlushLifeMemories();
        SaveWorld();
        if (g_Life.callPending)
        {
            std::fill(std::begin(keys), std::end(keys), false);
            sprintf_s(notice, "근황을 묻는 전화가 왔습니다. 한 달 동안의 생활 기록을 돌아봅니다.");
        }
        else
        {
            sprintf_s(notice,
                      "%d일차 · 적응도 %d · 안정된 생활 %d일 / 7일",
                      g_Life.day,
                      g_Life.adaptation,
                      g_Life.stableDays);
        }
    }
}

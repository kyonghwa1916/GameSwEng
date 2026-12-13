bool TryEnvironmentInteract(bool preferFacilities=false);
const game::Vector2 kLifeFarm{-95, -90};
const game::Vector2 kLifeHome{95, -90};

void PublishLifeEvents()
{
    for (const auto &event : g_Life.TakeEvents())
    {
        game::WorldEventType type = game::WorldEventType::Relationship;
        if (event.kind == "day")
        {
            type = game::WorldEventType::LifeDay;
        }
        else if (event.kind == "natural_death" || event.kind == "character_death")
        {
            type = game::WorldEventType::NaturalDeath;
        }
        else if (event.kind == "succession")
        {
            type = game::WorldEventType::Succession;
        }
        else if (event.kind == "stay_result")
        {
            type = game::WorldEventType::StayResult;
        }
        else if (event.kind == "arrival")
        {
            type = game::WorldEventType::CharacterTransition;
        }
        std::string target = event.resident >= 0 ? g_Life.PersonId(event.resident) : "";
        if (event.kind == "natural_death")
        {
            for (auto person = g_Life.memorials.rbegin(); person != g_Life.memorials.rend();
                 ++person)
            {
                if (person->resident == event.resident)
                {
                    target = "resident-" + std::to_string(person->resident) + "-person-" +
                             std::to_string(person->generation);
                    break;
                }
            }
        }
        g_WorldMonitor.Record(type,
                              event.resident >= 0 ? residents[event.resident].map : district,
                              event.text,
                              "character-" + std::to_string(event.character),
                              target);
    }
}

void ShowLifeMessage(const std::string &message, bool changed)
{
    if (changed)
    {
        PublishLifeEvents();
        if (!SaveWorld()) { RefreshMonitoring(true); return; }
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

bool HarvestReady()
{
    return g_Life.plantedDay >= 0 && g_Life.day - g_Life.plantedDay >= 3 && g_Life.waterings >= 2;
}

bool LifeFarmAction(bool share=false)
{
    std::string message;
    if (district != 0 || !Near(kLifeFarm.x, kLifeFarm.y, 45))
    {
        sprintf_s(notice, "마을마당의 작은 텃밭 곁에서 [스페이스] 또는 [E]를 누르세요.");
        return false;
    }
    if (share && (!HarvestReady() || homeEconomy.mealCrop >= 0)) {
        ShowLifeMessage("수확할 작물이 익고 공동부엌의 이전 식사가 끝나면 보낼 수 있습니다.", false);
        return false;
    }
    const bool planting=g_Life.plantedDay<0;
    if(planting && homeEconomy.Seeds(homeEconomy.selectedCrop)==0) {
        homeEconomy.selectedCrop=1-homeEconomy.selectedCrop;
        if(homeEconomy.Seeds(homeEconomy.selectedCrop)==0) {
            ShowLifeMessage("씨앗이 없습니다. 종묘점에서 씨앗을 구매하세요.",false);return false;
        }
    }
    const int crop=planting?homeEconomy.selectedCrop:(homeEconomy.plantedCrop<0?0:homeEconomy.plantedCrop);
    const int before = g_Life.harvests;
    const bool changed = g_Life.TendFarm(message);
    if(changed && planting) {
        homeEconomy.guideSteps|=32;
        --homeEconomy.Seeds(crop);homeEconomy.plantedCrop=crop;
        message=std::string(crop==1?"호박":"무")+" 씨앗 1개를 내 밭에 심었습니다. 3일이 지나고 두 번 이상 물을 주면 수확합니다.";
    }
    if (g_Life.harvests > before) {
        g_Audio.Play(game::SoundCue::Harvest);
        const int income=crop==1?12:5;
        if (share) {
            homeEconomy.mealCrop = crop;
            homeEconomy.mealDay = g_Life.day + 1;
            message = "공동부엌에 작물을 보냈습니다. 내일 생활거리 서쪽 공동부엌 식탁에서 만나요.";
        } else {
            if(coins<=2147483647-income) coins+=income;
            message = "작물을 판매했습니다. 적응도 +6 · 판매 수입 +" + std::to_string(income) + " 화폐.";
        }
        homeEconomy.plantedCrop=-1;

    }
    else if(changed) g_Audio.Play(game::SoundCue::Greeting);
    ShowLifeMessage(message, changed);
    return changed;
}

bool LifeRestAction()
{
    std::string message;
    if (district != 0 || !Near(kLifeHome.x, kLifeHome.y, 45))
    {
        sprintf_s(notice, "마을마당 오른쪽의 마을마당 벤치에서 [스페이스] 또는 [H]로 쉬세요.");
        return false;
    }
    const bool changed = g_Life.Rest(message);
    if (changed)
    {
        health = 100;
        g_Audio.Play(game::SoundCue::Rest);
    }
    ShowLifeMessage(message, changed);
    return changed;
}

bool ShareFocusedHarvest();
bool ExecuteFocusedInteraction();
bool TryLifeInteract() { return ExecuteFocusedInteraction(); }

void StartNextStay()
{
    std::string message;
    if (!g_Life.NextCharacter(message))
    {
        ShowLifeMessage(message, false);
        return;
    }
    ClearQuestModal();
    ResetEnvironment();
    homeEconomy.plantedCrop=-1;
    homeEconomy.ForgetSupper();
    homeEconomy.requestMemories={};
    homeEconomy.month={};
    if (homeEconomy.mealCrop >= 0) homeEconomy.mealDay = 1;
    homeEconomy.guideSteps=homeEconomy.furniture?8:0;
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
    pendingChoice = socialNpc = -1;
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
    if(InvitationOffered()) {
        if(key=='1' || key=='2') {
            auto &s=homeEconomy.month;
            s.invitation=key=='1'?game::Invitation::Accepted:game::Invitation::Declined;
            ShowLifeMessage(key=='1'?std::to_string(s.meetingDay)+"일차부터 "+districtNames[residents[s.host].map]+"에서 "+g_Life.ResidentName(s.host)+" 님을 만나세요.":"이번에는 쉬겠다고 답장을 보냈습니다.",true);
        }
        return true;
    }
    if(greetingResident>=0) {
        if(key==' ' || key=='e' || key==27) greetingResident=-1;
        return true;
    }
    if(shopOpen>=0) {
        if(key==27 || key==' ') shopOpen=-1;
        else if(key=='\t') {
            homeEconomy.selectedCrop=1-homeEconomy.selectedCrop;
            if(!SaveWorld()) homeEconomy.selectedCrop=1-homeEconomy.selectedCrop;
        }
        else if(key>='1' && key<='5') BuyShopItem(key-'1');
        return true;
    }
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
            if(changed) {homeEconomy.guideSteps|=2;g_Audio.Play(game::SoundCue::Greeting);}
            ShowLifeMessage(message, changed);
        }
        else if(key=='5' && (socialNpc==1 || socialNpc==2)) {
            shopOpen=socialNpc==1?1:0;socialNpc=-1;
        }
        else if (key == '4')
        {
            socialNpc = -1;
            QuestInteract();
        }
        return true;
    }
    if (tutorialStage >= 8 && !QuestModal() && !journal && pendingChoice < 0)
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
        if (key == 'g') return ShareFocusedHarvest();
        if (key == 'e')
        {
            if(!TryLifeInteract()) QuestInteract();
            return true;
        }
        if (key == 'h')
        {
            if (!TryEnvironmentInteract(true)) LifeRestAction();
            return true;
        }
    }
    return false;
}

void TickLife(double dt)
{
    const bool visiting=g_Life.outcome==game::StayOutcome::Visiting;
    const bool changed = g_Life.Advance(dt * lifeTimeScale);
    clockTime = std::fmod(8 + static_cast<float>(g_Life.daySeconds / game::SecondsPerLifeDay) * 24, 24.f);
    if (changed)
    {
        if(visiting && g_Life.outcome!=game::StayOutcome::Visiting) homeEconomy.month.closing=RecallMonth();
        PublishLifeEvents();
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

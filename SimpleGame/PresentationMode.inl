// Presentation presets use a separate save directory. Normal progress is checkpointed once.
bool RestoreNormalPlay()
{
    if(!demoActive) {demoMenuOpen=false;if(demoFromTitle) {titleOpen=true;titleSelection=titleHasSave?0:1;demoFromTitle=false;}return true;}
    const auto presentationDirectory=g_SaveDirectory;
    g_SaveDirectory=demoOriginalDirectory;
    if((!demoFromTitle || titleHasSave) && !LoadWorld()) {
        g_SaveDirectory=presentationDirectory;
        demoMenuOpen=true;
        ShowLifeMessage("일반 저장을 불러오지 못했습니다. 시연을 유지합니다. [9]로 복귀를 다시 시도하세요.",false);
        return false;
    }
    demoActive=demoMenuOpen=false;
    demoOriginalDirectory.clear();
    if(demoFromTitle) {titleOpen=true;titleSelection=titleHasSave?0:1;demoFromTitle=false;}
    ShowLifeMessage("시연을 마치고 시작 전의 일반 진행으로 돌아왔습니다.",false);
    return true;
}

bool StartPresentation(int preset)
{
    if(preset<1 || preset>7) return false;
    if(!demoActive) {
        // Failure must leave both the current session and its save path untouched.
        const auto directory=g_SaveDirectory+L"/presentation";
        if(!game::EnsureDirectory(directory)) {
            ShowLifeMessage("시연 저장 폴더를 만들 수 없습니다. 현재 진행은 유지합니다.",false);return false;
        }
        if(!demoFromTitle && !SaveWorld()) return false;
        demoOriginalDirectory=g_SaveDirectory;
        g_SaveDirectory=directory;
        demoActive=true;
    }
    // No backup/reset of the normal save can occur after this point.
    if(!ResetWorld()) {demoMenuOpen=true;return false;}
    tutorialStage=8;tutorialPage=-1;demoMenuOpen=false;
    coins=180;rain=false;
    homeEconomy.radishSeeds=6;homeEconomy.squashSeeds=4;
    homeEconomy.guideSteps=3;
    g_Life.adaptation=75;
    switch(preset) {
    case 1: g_PlayerX=0;g_PlayerY=20;break;
    case 2: g_PlayerX=160;g_PlayerY=125;shopOpen=1;break;
    case 3:
        g_PlayerX=kLifeFarm.x;g_PlayerY=kLifeFarm.y-30;
        g_Life.day=4;g_Life.calendarDay=3;
        g_Life.plantedDay=1;g_Life.wateredDay=3;g_Life.waterings=2;
        homeEconomy.plantedCrop=1;homeEconomy.guideSteps|=32;
        break;
    case 4: {
        const auto p=game::WorldPoint(1,{-160,125});
        district=1;g_PlayerX=p.x;g_PlayerY=p.y;shopOpen=0;
        break;
    }
    case 5:
        homeEconomy.furniture=31;homeEconomy.guideSteps|=24;
        interiorMap=2;g_PlayerX=277.5f;g_PlayerY=210;
        break;
    case 6:
        g_Life.daySeconds=70;g_PlayerX=95;g_PlayerY=-122;
        homeEconomy.furniture=31;
        break;
    case 7:
        g_Life.day=30;g_Life.calendarDay=29;
        g_Life.adaptation=82;g_Life.stableDays=12;g_Life.stableSeconds=12*game::SecondsPerLifeDay;
        g_Life.totalContacts=24;g_Life.harvests=5;
        for(auto &bond:g_Life.bonds) {bond.affinity=42;bond.trust=35;bond.familiarity=30;}
        homeEconomy.furniture=31;homeEconomy.guideSteps=63;
        g_Life.outcome=game::StayOutcome::Settled;g_Life.callPending=true;
        break;
    }
    clockTime=std::fmod(8+static_cast<float>(g_Life.daySeconds/game::SecondsPerLifeDay)*24,24.f);
    ResetResidentRoutines();
    g_Scene.Update(0);
    if(!SaveWorld()) {demoMenuOpen=true;return false;}
    const char *hints[]={"","[Tab] 생활 안내",
        "숫자 키로 씨앗 구매 · Space로 닫기 · [F2] 다음 시연",
        "시연 3 · 공동밭에 수확할 작물이 익었습니다.",
        "숫자 키로 가구 구매 → [F2][5] 완성된 집 보기",
        "시연 5 · 가구를 갖춘 집입니다.",
        "[F6] 시간 배속 · [M] 소리",
        "한 달 결과 요약 · [1] 계속 생활 · [F2] 시연 메뉴"};
    ShowLifeMessage(hints[preset],false);
    return true;
}

void PresentationNextDay()
{
    if(!demoActive) {ShowLifeMessage("먼저 [1~7] 시연 장면을 선택하세요.",false);return;}
    if(g_Life.callPending || g_Life.outcome==game::StayOutcome::Returned ||
       g_Life.outcome==game::StayOutcome::Deceased) {
        ShowLifeMessage("결과 화면을 확인하거나 다른 시연 장면을 선택하세요.",false);return;
    }
    ClearQuestModal();shopOpen=socialNpc=pendingChoice=-1;
    journal=helpOpen=lifeJournalOpen=nextCharacterPrompt=false;
    demoMenuOpen=false;
    TickLife(game::SecondsPerLifeDay-g_Life.daySeconds);
    ShowLifeMessage("시연: 하루를 진행했습니다. [Space] 밭 돌보기 · [F2] 시연 메뉴",false);
}

bool HandlePresentationInput(unsigned char key)
{
    if(!demoMenuOpen) return false;
    if(key==27 || key==' ') {
        demoMenuOpen=false;
        if(demoFromTitle && !demoActive) {titleOpen=true;titleSelection=titleHasSave?0:1;demoFromTitle=false;}
    }
    else if(key>='1' && key<='7') StartPresentation(key-'0');
    else if(key=='8') PresentationNextDay();
    else if(key=='9') RestoreNormalPlay();
    return true;
}

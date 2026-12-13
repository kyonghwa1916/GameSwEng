// Exercises the production game state machine without creating an OpenGL window.
// Internal functions remain private to the game; this test includes their translation unit.
#include "../SimpleGame/GameApplication.cpp"
#include <stdexcept>

namespace
{
int checks = 0;

void Check(bool condition, const char *message)
{
    ++checks;
    if (!condition)
    {
        throw std::runtime_error(message);
    }
}

void Press(unsigned char key)
{
    KeyInput(key, 0, 0);
    keys[key] = false;
    g_Scene.Update(0);
}

void WalkTo(float x, float y, float tolerance=3)
{
    int frames = 0;
    while (std::hypot(g_PlayerX - x, g_PlayerY - y) > tolerance && frames++ < 1200)
    {
        keys['a'] = g_PlayerX > x + 2;
        keys['d'] = g_PlayerX < x - 2;
        keys['s'] = g_PlayerY > y + 2;
        keys['w'] = g_PlayerY < y - 2;
        g_Scene.Update(1.f / 60);
    }
    std::fill(std::begin(keys), std::end(keys), false);
    if(frames>=1200) std::fprintf(stderr,"Walk target %.1f %.1f; stopped %.1f %.1f; chapter %d\n",x,y,g_PlayerX,g_PlayerY,tutorialStage);
    Check(frames < 1200, "Walking route blocked");
}

void ReadTutorial()
{
    int pages = 0;
    while (tutorialPage >= 0 && pages++ < 20)
    {
        Press(' ');
    }
    Check(pages < 20, "Tutorial dialogue cannot finish");
}

void Visit(int map, float x, float y)
{
    district = map; // Test fixture only; production movement never teleports.
    const auto world = game::WorldPoint(map, {x, y});
    g_PlayerX = world.x;
    g_PlayerY = world.y;
    g_Scene.Update(0);
}

void SelectQuestAtNpc(int q, int npc)
{
    const auto p = ActorPosition(residents[npc].name, {residents[npc].x, residents[npc].y});
    const auto origin = game::RegionOrigin(residents[npc].map);
    Visit(residents[npc].map, p.x - origin.x, p.y - origin.y);
    Press(' ');
    if (socialNpc >= 0)
    {
        Press('4');
    }
    Check(talkNpc == npc, "NPC dialogue did not open");
    const auto option = std::find(talkOptions.begin(), talkOptions.end(), q);
    Check(option != talkOptions.end(), "Required quest dialogue missing");
    Press(static_cast<unsigned char>('1' + (option - talkOptions.begin())));
}

void CloseResult(int choice)
{
    for (int i = 0; i < 10; ++i)
    {
        if (acceptedQuest >= 0 || readQuest >= 0)
        {
            Press(' ');
        }
        else if (pendingChoice >= 0)
        {
            Press(static_cast<unsigned char>('0' + choice));
        }
        else if (repairing)
        {
            Press('2');
            Press('1');
            Press('3');
        }
        else
        {
            return;
        }
    }
    Check(false, "Quest modal cannot close");
}

void CompleteQuest(int q, int choice, bool saveReportFixture=false)
{
    if (progress[q].stage == 0)
    {
        SelectQuestAtNpc(q, q);
        CloseResult(choice);
    }
    int steps = 0;
    while (progress[q].stage == 1 && steps++ < 15)
    {
        const auto *step = CurrentStep(q);
        Check(step != nullptr, "Active quest has no step");
        if (step->npc >= 0)
        {
            SelectQuestAtNpc(q, step->npc);
        }
        else
        {
            Visit(step->map, step->x, step->y);
            Press(' ');
        }
        CloseResult(choice);
    }
    Check(progress[q].stage == 2, "Quest did not reach reporting phase");
    if(saveReportFixture) {
        Visit(residents[q].map,residents[q].x,residents[q].y-38);
        const auto name=L"report-"+std::to_wstring(q)+L"-"+std::to_wstring(choice)+L".txt";
        Check(SaveWorld() && CopyFileW(SavePath().c_str(),SavePath(name.c_str()).c_str(),FALSE),
              "Cannot create isolated report fixture");
    }
    SelectQuestAtNpc(q, q);
    Check(progress[q].stage == 3, "Quest report did not complete");
    const int beforeCoins = coins;
    FinishRequest(q);
    Check(coins == beforeCoins, "Repeated report duplicated rewards");
}
} // namespace

int main(int argc,char **argv)
{
    SetConsoleOutputCP(CP_UTF8);
    try
    {
        Check(FindResourceW(nullptr, L"MONITOR_HTML", MAKEINTRESOURCEW(10)) != nullptr,
              "Dashboard HTML resource is missing");
        Check(FindResourceW(nullptr, L"MONITOR_CSS", MAKEINTRESOURCEW(10)) != nullptr,
              "Dashboard CSS resource is missing");
        Check(FindResourceW(nullptr, L"MONITOR_JS", MAKEINTRESOURCEW(10)) != nullptr,
              "Dashboard JS resource is missing");
        g_SaveDirectory =
            game::ExecutableDirectory() + L"/qa-" + std::to_wstring(GetCurrentProcessId());
        Check(game::EnsureDirectory(g_SaveDirectory), "Cannot create isolated QA directory");
        const auto fixedWidth = [](wchar_t)
        {
            return 16.f;
        };
        const auto wrapped = LayoutUiText(L"가나다라마바사아자차카타파하", 64, 4, fixedWidth);
        Check(wrapped.size() == 4 && wrapped[0] == L"가나다라",
              "Korean text does not wrap at panel bounds");
        const auto shortened = LayoutUiText(L"가나다라마바사", 64, 1, fixedWidth);
        Check(shortened.size() == 1 && shortened[0] == L"가나다…",
              "Single-line ellipsis exceeds its panel");
        Check(LayoutUiText(L"첫 줄\n둘째 줄", 200, 2, fixedWidth).size() == 2,
              "Explicit text newline ignored");
        g_MeshCache.Initialize(g_SaveDirectory + L"/mesh_cache",
                               [](const std::string &)
                               {
                               });
        InitializeScene();
        ResetWorld();tutorialStage=8;tutorialPage=-1;
        g_Life.Advance(10*game::SecondsPerLifeDay);
        SelectQuestAtNpc(0,0);CloseResult(1);
        SelectQuestAtNpc(0,1);CloseResult(1);
        Visit(0,290,100);Press(' ');CloseResult(1);
        Visit(0,-160,42);
        Check(progress[0].items==2 && !OfferMidmonthVisit(),"Month fixture or early invitation invalid");
        if(argc==2 && std::string(argv[1])=="--month-fixture")
            Check(SaveWorld() && CopyFileW(SavePath().c_str(),SavePath(L"midmonth-start.txt").c_str(),FALSE),
                  "Cannot save isolated midmonth start");
        g_Life.Advance(game::SecondsPerLifeDay);
        g_Life.bonds={};
        Check(!OfferMidmonthVisit(),"Stranger issued a personal invitation");
        g_Life.bonds[4].trust=30;
        Check(OfferMidmonthVisit() && homeEconomy.month.host==4 && !VisitAvailable(4),"Wrong invitation host or premature meeting");
        Check(SaveWorld() && LoadWorld() && InvitationOffered(),"Invitation lost on reload");
        Press('2');
        Check(!OfferMidmonthVisit() && !VisitAvailable(4),"Declined invitation was offered again");
        Check(RecallMonth().find(visitScenes[4].recollection)==std::string::npos,"Declined invitation appeared as attended in call");
        homeEconomy.month={};
        Check(OfferMidmonthVisit(),"Cannot prepare accepted invitation");
        Press('1');g_Life.Advance(game::SecondsPerLifeDay);
        Check(SaveWorld() && LoadWorld() && VisitAvailable(4),"Accepted appointment lost on reload");
        Visit(residents[4].map,residents[4].x,residents[4].y-30);
        Press('e');
        Check(homeEconomy.month.invitation==game::Invitation::Attended && greetingResident==4,"Appointment did not play at host");
        Press(' ');
        g_Life.adaptation=75;
        TickLife(18*game::SecondsPerLifeDay);
        Check(g_Life.outcome==game::StayOutcome::Settled && g_Life.callPending,"Expected settlement call");
        const auto frozenCall=MonthCallMemory();
        Check(frozenCall.find(visitScenes[4].recollection)!=std::string::npos && SaveWorld() && LoadWorld(),
              "Settlement call omitted actual visit");
        homeEconomy.month.lastDish=1;
        Check(MonthCallMemory()==frozenCall,"End-of-month account changed after settlement");
        StartNextStay();
        Check(homeEconomy.month.host<0 && homeEconomy.month.closing.empty() && homeEconomy.month.lastDish<0,
              "New guest inherited personal invitation or ending");
        for(int q=0;q<7;++q) for(int choice:{1,2}) {
            ResetWorld();tutorialStage=8;tutorialPage=-1;
            CompleteQuest(q,choice,argc==2 && std::string(argv[1])=="--request-fixtures");
            TickWorld(.01f);
            Check(greetingResident<0,"Request greeting interrupted the report");
            Visit(residents[q].map,0,0);TickWorld(.01f);
            Check(LoadWorld() && homeEconomy.requestMemories[q].departed,"Departure not retained on reload");
            Visit(residents[q].map,residents[q].x,residents[q].y-35);
            TickWorld(.01f);
            Check(greetingResident==q && greetingLine==requestGreeting[q][choice-1],"Wrong resident or branch after reunion");
            Press(' ');TickWorld(.01f);
            Check(greetingResident<0 && LoadWorld() && homeEconomy.requestMemories[q].generation<0,
                  "Reunion repeated after dismissal or reload");
        }
        ResetWorld();

        // The first chapter is played with actual key handling, movement, collision and warps.
        ReadTutorial();
        Check(tutorialStage == 1, "Opening did not lead to exploration");
        Press(' ');
        Check(tutorialPage == -1, "Distant interaction advanced tutorial");
        for (int stage = 1; stage <= 5; ++stage)
        {
            Check(tutorialStage == stage, "Unexpected tutorial stage");
            WalkTo(g_PlayerX,0);
            WalkTo(TutorialX(),0);
            WalkTo(TutorialX(), TutorialY(),34);
            Press(' ');
            Check(tutorialPage == 0, "Tutorial target cannot be interacted with");
            Check(SaveWorld() && LoadWorld(), "Tutorial save/load round trip failed");
            const int rewardCoins = coins;
            ReadTutorial();
            Check(coins == rewardCoins, "Tutorial dialogue duplicated rewards");
        }
        Check(coins == 10 && experience == 30, "First request reward incorrect");
        Check(progress[0].items == 2, "Watch acquisition was not recorded");
        WalkTo(warpX[0], warpY[0]);
        Press(' ');
        Check(tutorialStage == 7 && district == 0 && std::abs(g_PlayerX - warpX[0]) < 4,
              "Wayfinding sign unexpectedly teleported or changed the world");
        WalkTo(TutorialX(),0);
        WalkTo(TutorialX(), TutorialY(),34);
        Check(district == 1 && g_PlayerX < -1400,
              "Could not walk continuously into the western neighborhood");
        Press(' ');
        ReadTutorial();
        Check(tutorialStage == 8 && tracked == 2, "First chapter did not finish");
        SpecialKeyInput(GLFW_KEY_F1, 0, 0);
        const float pausedX = g_PlayerX;
        keys['d'] = true;
        TickWorld(.05f);
        Check(helpOpen && g_PlayerX == pausedX, "Help panel did not pause movement");
        Press(27);
        Check(!helpOpen && !confirmExit, "Escape did not close help safely");
        std::fill(std::begin(keys), std::end(keys), false);
        Press(27);
        Check(confirmExit, "Escape immediately exited instead of opening confirmation");
        Press('2');
        Check(!confirmExit, "Exit confirmation could not be cancelled");
        const double beforeOnlineTime = g_Life.daySeconds;
        g_LifeFrameSeconds = 1;
        TickWorld(.05f);
        g_LifeFrameSeconds = -1;
        Check(std::abs(g_Life.daySeconds - beforeOnlineTime - 1) < .001,
              "Life clock incorrectly used the movement frame-time clamp");
        Visit(0, -270, 320);
        keys['s'] = true;
        for (int i = 0; i < 30; ++i)
        {
            g_Scene.Update(.016f);
        }
        Check(g_PlayerY > 305, "Northern building collision teleported player south");
        std::fill(std::begin(keys), std::end(keys), false);
        Visit(0, -492, 200);
        keys['d'] = keys['w'] = true;
        g_Scene.Update(.05f);
        Check(g_PlayerX < -489 && g_PlayerY > 200,
              "Wall collision failed to slide along free axis");
        std::fill(std::begin(keys), std::end(keys), false);
        std::puts("PASS: first chapter, real movement, reward idempotency and page saves");

        for (int q = 0; q < 7; ++q)
        {
            CompleteQuest(q, 1);
        }
        Check(Completed() == 7, "All seven requests did not complete");
        Check(g_Life.outcome == game::StayOutcome::Visiting,
              "Quest completion incorrectly forced a life ending");
        for (int i = 0; i < 30; ++i)
        {
            TickLife(120);
        }
        Check(g_Life.callPending && g_Life.outcome == game::StayOutcome::Settled,
              "Monthly settlement call failed");
        Check(SaveWorld() && CopyFileW(SavePath().c_str(),SavePath(L"monthly-result-demo.txt").c_str(),FALSE),
              "Monthly result fixture could not be saved");
        Press('1');
        Check(!g_Life.callPending, "Settlement call could not be acknowledged");
        Press('t');Check(g_Life.callPending,"Monthly result cannot be reopened with T");
        Press('1');
        const int savedCoins = coins;
        Check(SaveWorld(), "Completed game did not save");
        coins = 0;
        Check(LoadWorld() && coins == savedCoins && g_Life.outcome == game::StayOutcome::Settled,
              "Completed save did not restore");
        std::puts("PASS: seven requests, repair, choices, ending and completed save");

        ResetWorld();
        tutorialStage = 8;
        tutorialPage = -1;
        CompleteQuest(4, 2);
        Check(progress[4].items == 4 && progress[4].choice == 2,
              "Delivery-first letter branch failed");

        // A malformed save must leave the current live state and open dialogue intact.
        Visit(1, residents[2].x, residents[2].y);
        Press(' ');
        if (socialNpc >= 0)
        {
            Press('4');
        }
        const int beforeNpc = talkNpc;
        const int beforeDistrict = district;
        const int beforeCoins = coins;
        std::ofstream broken(SavePath().c_str());
        broken << "ONEMONTH1\n0 0 0 1 0 0 0 0 0\n";
        for (int q = 0; q < 7; ++q)
        {
            broken << "0 0 0 0\n";
        }
        broken << "99 0\n";
        broken.close();
        Check(!LoadWorld(), "Invalid tutorial save accepted");
        Check(talkNpc == beforeNpc && district == beforeDistrict && coins == beforeCoins,
              "Invalid save mutated live state or dialogue");
        std::puts("PASS: alternate letter branch and transactional invalid-save rejection");

        ClearQuestModal();
        pendingChoice = -1;
        journal = false;
        Visit(0, kLifeFarm.x, kLifeFarm.y);
        Press('e');
        Check(g_Life.plantedDay == g_Life.day, "Farm input did not plant");
        Check(LoadWorld() && g_Life.plantedDay == g_Life.day, "Farm was not persisted");
        const auto normalDirectory = g_SaveDirectory;
        g_SaveDirectory += L"/missing-parent/missing-child";
        Check(!SaveWorld(), "Unwritable save reported success");
        g_SaveDirectory = normalDirectory;
        std::puts("PASS: persistent farming and explicit save failure");

        ResetWorld();
        tutorialStage = 8;
        tutorialPage = -1;
        ResetResidentRoutines();
        clockTime = 9.5f;
        Check(ResidentPhase(3)==1 && ResidentPhase(1)==0,
              "Residents still start their morning walk simultaneously");
        clockTime = 12;
        Check(ResidentPhase(2)==2 && ResidentPhase(5)==1,
              "Residents still share the same lunch schedule");
        clockTime = 19.2f;
        Check(ResidentPhase(6)==5 && ResidentPhase(2)==4,
              "Early and late homecoming schedules did not separate");
        clockTime = 21;
        float travel[7] = {};
        g_LifeFrameSeconds = -1;
        for(int i=0;i<7;++i) {
            residentRoutines[i]=ResidentRoutine{};
            auto &actor=*g_Scene.Find(residents[i].name);
            const game::Vector2 start{i%2?80.f:-80.f,-60};
            actor.Position()=start;
            TickResident(i,actor,.1f);
            travel[i]=std::hypot(actor.Position().x-start.x,actor.Position().y-start.y);
            Check(std::fabs(travel[i]-residentMovement[i].speed*.1f)<.01f,
                  "Resident did not move at their own configured pace");
            Check(ResidentPause(i,2,0)>ResidentPause(i,0,0),
                  "Resident lunch does not include a longer rest");
            for(int j=0;j<i;++j)
                Check(std::fabs(travel[i]-travel[j])>.01f,"Residents share the same walking pace");
        }
        Check(travel[4]>travel[2] && travel[2]>travel[6],
              "Equipment worker, merchant and elder have no distinct pace");
        clockTime=8;
        ResetResidentRoutines();
        bool routesClear = true, destinationsClear = true;
        // Exercise every activity/variation, including a route around the entire home.
        for (int i = 0; i < 7; ++i)
        {
            for (int phase = 0; phase < 6; ++phase)
            {
                for (int visit = 0; visit < 4; ++visit)
                {
                    const auto goal = ResidentDestination(i, phase, visit);
                    const auto start = ResidentPorch(i);
                    const auto route = ResidentRoute(residents[i].map, start, goal);
                    destinationsClear &= ResidentWalkable(residents[i].map, goal);
                    routesClear &= !route.empty();
                    auto previous = start;
                    for (const auto p : route)
                    {
                        for (int sample = 0; sample <= 10; ++sample)
                        {
                            const float t = sample / 10.f;
                            routesClear &= ResidentWalkable(residents[i].map,
                                                            {previous.x + (p.x - previous.x) * t,
                                                             previous.y + (p.y - previous.y) * t},
                                                            0);
                        }
                        previous = p;
                    }
                }
            }
        }
        Check(destinationsClear && routesClear,
              "Routine destinations/routes cross a solid building");
        bool movementClear = true, allReturned = true;
        for (float hour : {8.f, 11.f, 13.f, 15.f, 18.f, 21.f})
        {
            clockTime = hour;
            for (int frame = 0; frame < 600; ++frame)
            {
                for (int i = 0; i < 7; ++i)
                {
                    auto &actor = *g_Scene.Find(residents[i].name);
                    TickResident(i, actor, .1f);
                    movementClear &= ResidentWalkable(residents[i].map, actor.Position(), 0);
                }
            }
        }
        for (int i = 0; i < 7; ++i)
        {
            allReturned &= residentRoutines[i].atHome;
            const auto p = g_Scene.Find(residents[i].name)->Position();
            socialNpc = i;
            TickResident(i, *g_Scene.Find(residents[i].name), 1);
            Check(p.x == g_Scene.Find(residents[i].name)->Position().x &&
                      p.y == g_Scene.Find(residents[i].name)->Position().y,
                  "Resident walked away during conversation");
            socialNpc = -1;
            Visit(residents[i].map, residentHomes[i].house.x, residentHomes[i].house.y + 40);
            const auto *blocking = g_Scene.BlockingAt({g_PlayerX, g_PlayerY});
            Check(blocking && blocking->Name() == "resident-home-" + std::to_string(i),
                  "Resident home does not block movement in its own district");
        }
        Check(movementClear && allReturned,
              "Daily routines cannot return home without crossing walls");
        Visit(0, 0, 0);
        clockTime = 11;
        const auto beforeRoam = g_Scene.Find(residents[0].name)->Position();
        for (int frame = 0; frame < 100; ++frame)
        {
            TickResident(0, *g_Scene.Find(residents[0].name), .1f);
        }
        const auto afterRoam = g_Scene.Find(residents[0].name)->Position();
        Check(std::hypot(afterRoam.x - beforeRoam.x, afterRoam.y - beforeRoam.y) > 50,
              "Resident has no autonomous roaming");
        helpOpen = true;
        TickResident(0, *g_Scene.Find(residents[0].name), 10);
        Check(g_Scene.Find(residents[0].name)->Position().x == afterRoam.x &&
                  g_Scene.Find(residents[0].name)->Position().y == afterRoam.y,
              "Resident routine advanced while life time is paused");
        helpOpen = false;
        clockTime = 21;
        ResetResidentRoutines();
        Check(residentRoutines[0].atHome, "Evening save restore did not place resident at home");
        g_Scene.Find(residents[6].name)->Position() = {residents[6].x, residents[6].y};
        g_LifeFrameSeconds = .5;
        TickResident(6, *g_Scene.Find(residents[6].name), .05f);
        g_LifeFrameSeconds = -1;
        const auto unclamped = g_Scene.Find(residents[6].name)->Position();
        Check(std::hypot(unclamped.x - residents[6].x, unclamped.y - residents[6].y) > 10,
              "Resident routes used the player movement clamp instead of active life seconds");
        const bool walkingBeforeRender = npcWalking[6];
        g_Scene.Update(0);
        Check(walkingBeforeRender && npcWalking[6],
              "Render-only scene update erased NPC locomotion state");
        // Whole online days, including activity changes while halfway along a route.
        // A fixed-phase route test cannot catch a slow elder running out of night.
        for (int day = 0; day < 3; ++day)
        {
            g_Life.calendarDay = day;
            clockTime = 8;
            ResetResidentRoutines();
            for (int frame = 0; frame < 1200; ++frame)
            {
                clockTime = 8 + frame / 1200.f * 16;
                TickResident(6, *g_Scene.Find(residents[6].name), .1f);
            }
            Check(residentRoutines[6].atHome,
                  "Slow resident cannot finish home route before midnight");
        }
        clockTime = 21;
        ResetResidentRoutines();
        Press('b');
        Press('4');
        Check(lifeJournalOpen && lifeJournalTab == 3, "Home/routine journal tab cannot open");
        Press('b');
        for (auto &p : progress)
        {
            p.stage = 3;
        }
        const auto beforeCompleteClock = g_Life.daySeconds;
        TickWorld(.1f);
        Check(g_Life.daySeconds > beforeCompleteClock,
              "Completing all requests stopped the living village clock");
        std::puts("PASS: seven homes, collision-safe daily routines, pause and journal");

        ResetWorld();
        tutorialStage = 8;
        tutorialPage = -1;
        WalkTo(-1400, 0);
        Check(district == 1, "West lane did not enter the existing neighborhood");
        WalkTo(0, 0);
        WalkTo(1400, 0);
        Check(district == 4, "East lane is not continuous");
        WalkTo(0, 0);
        WalkTo(0, 1200);
        Check(district == 3, "North lane is not continuous");
        WalkTo(0, 0);
        WalkTo(0, -1200);
        Check(district == 2, "South lane is not continuous");
        for (int map = 0; map < 5; ++map)
        {
            const auto wall = game::WorldPoint(map, {-270, 200});
            Check(g_Scene.BlockingAt(wall) != nullptr,
                  "A connected neighborhood lost its building collision");
            Check(g_Scene.Find("district-" + std::to_string(map))->IsVisible(),
                  "Connected region was unloaded/hidden");
        }
        Visit(0, game::WorldLimitX, 0);
        keys['d'] = true;
        TickWorld(.05f);
        keys['d'] = false;
        Check(g_PlayerX == game::WorldLimitX, "East world boundary failed");
        Check(!playerWalking, "Blocked movement must not animate the legs");
        const float priorPhase = playerWalkPhase;
        keys['a'] = true;
        TickWorld(.05f);
        keys['a'] = false; // Remote input restores physical keys before rendering.
        g_Scene.Update(0);
        Check(playerWalking && playerWalkPhase != priorPhase && playerHeading < 0,
              "Remote step lost its stride or direction before drawing");
        TickWorld(.05f);
        Check(!playerWalking, "Stationary player continued walking");
        Visit(0, -game::WorldLimitX, 0);
        keys['a'] = true;
        TickWorld(.05f);
        keys['a'] = false;
        Check(g_PlayerX == -game::WorldLimitX, "West world boundary failed");
        Visit(0, 0, game::WorldLimitY);
        keys['w'] = true;
        TickWorld(.05f);
        keys['w'] = false;
        Check(g_PlayerY == game::WorldLimitY, "North world boundary failed");
        Visit(0, 0, -game::WorldLimitY);
        keys['s'] = true;
        TickWorld(.05f);
        keys['s'] = false;
        Check(g_PlayerY == -game::WorldLimitY, "South world boundary failed");
        g_PlayerX = 2050;
        g_PlayerY = 1750;
        district = game::NeighborhoodAt({g_PlayerX, g_PlayerY});
        Check(SaveWorld(), "Expanded world position failed to save");
        g_PlayerX = g_PlayerY = 0;
        Check(LoadWorld() && g_PlayerX == 2050 && g_PlayerY == 1750,
              "Expanded world position failed to restore");
        std::ifstream currentSave(SavePath().c_str());
        const std::string saved((std::istreambuf_iterator<char>(currentSave)), {});
        currentSave.close();
        const auto secondLine = saved.find('\n', saved.find('\n') + 1);
        std::ofstream legacy(SavePath().c_str());
        legacy << "ONEMONTH1\n1 -160 80 " << level << ' ' << experience << ' ' << coins << ' '
               << weapon << ' ' << ending << ' ' << tracked << '\n'
               << saved.substr(secondLine + 1);
        legacy.close();
        Check(LoadWorld() && district == 1 && g_PlayerX == -1560 && g_PlayerY == 80,
              "Legacy local-coordinate save migration failed");
        Check(SaveWorld(), "Migrated world failed to save");
        std::ifstream migrated(SavePath().c_str());
        std::string saveTag;
        migrated >> saveTag;
        Check(saveTag == "ONEMONTH3",
              "New world did not write the versioned global-coordinate save");
        migrated.close();
        Check(MigrateTutorialPage(0,3)==3 && MigrateTutorialPage(0,4)==3,
              "Removed introduction page did not migrate to the next live page");
        Check(MigrateTutorialPage(4,1)==1 && MigrateTutorialPage(4,3)==1 && MigrateTutorialPage(4,4)==1,
              "Removed archive pages did not migrate to journal hand-in");
        Check(MigrateTutorialPage(7,6)==6 && MigrateTutorialPage(7,8)==7,
              "Final chapter page migration skipped gameplay instructions");
        ResetWorld(); tutorialStage=8; tutorialPage=-1;
        Visit(0,-277.5f,125);
        Check(TryEnvironmentInteract() && interiorMap==0,"Public building entry failed");
        Check(!BodyBlocked({-277.5f,180}) && BodyBlocked({-470,200}),"Interior walls failed");
        Check(BodyBlocked({-295,250}),"Interior furniture failed");
        Check(SaveWorld(),"Interior save failed");
        Check(LoadWorld() && interiorMap==-1 && g_PlayerY==125,"Interior save trapped player in wall");
        Visit(0,-277.5f,125); TryEnvironmentInteract();
        Check(TryEnvironmentInteract() && interiorMap==-1,"Public building exit failed");
        Visit(0,95,-122); TryEnvironmentInteract();
        Check(seatedBench==0,"Bench seating failed");
        TickEnvironment(.4f);
        const auto sx=g_PlayerX,sy=g_PlayerY;
        keys['d']=true; TickWorld(.05f); keys['d']=false;
        Check(g_PlayerX==sx && g_PlayerY==sy && seatBlend==1,"Seated movement was not suppressed");
        Check(PersistentPlayerPosition().y==-122,"Seated save point is blocked");
        TryEnvironmentInteract(); TickEnvironment(.4f);
        Check(seatedBench==-1 && seatBlend==0 && g_PlayerY==-122,"Stand transition failed");
        sprintf_s(notice,"temporary regression notice"); TickEnvironment(.01f); TickEnvironment(3.01f);
        Check(!notice[0],"Notice did not expire after three seconds");
        g_Life=game::LifeSimulation(); TickLife(60);
        Check(std::fabs(clockTime-20)<.001f,"Clock is not a full 24-hour cycle");
        TickLife(60);
        Check(std::fabs(clockTime-8)<.001f && g_Life.day==2,"Clock day wrap is discontinuous");
        journal=false; Press('\t'); Check(journal,"Tab did not open current objectives");
        Press('\t'); Check(!journal,"Tab did not close objectives");
        std::puts("PASS: interiors, body collision, seating, transient UI and full-day clock");
        ResetWorld(); tutorialStage=8; tutorialPage=-1;
        for(const auto &tree:game::WorldTrees())
            Check(game::TreeBlocks(tree.position,10),"Rendered tree has no trunk collision");
        Visit(3,-70,355);
        keys['d']=true; TickWorld(1); keys['d']=false;
        Check(g_PlayerX<0 && !game::TreeBlocks({g_PlayerX,g_PlayerY},10),
              "Player tunneled through an orchard trunk");
        Check(!BodyBlocked(game::WorldPoint(3,{45,355})),"Tree leaves incorrectly block movement");
        const float treeStopY=g_PlayerY;
        keys['w']=true; TickWorld(.1f); keys['w']=false;
        Check(g_PlayerY>treeStopY,"Player cannot step around a tree");
        Visit(0,-205,80);
        auto &person0=*g_Scene.Find(residents[0].name);
        auto &person1=*g_Scene.Find(residents[1].name);
        person0.Position()={-160,80};person1.Position()={160,80};
        keys['d']=true; TickWorld(1); keys['d']=false;
        Check(g_PlayerX<-160 && std::hypot(g_PlayerX+160,g_PlayerY-80)>=28,
              "Player tunneled through a resident");
        Check(game::ApproachesPerson({-40,0},{40,0},{0,0}),
              "Swept person collision missed a complete crossing");
        Check(!game::ApproachesPerson({1,0},{5,0},{0,0}),
              "An old overlapping save cannot step out of a person");
        // A live NPC must navigate around either a player or a stationary neighbour.
        for(int blocker=0;blocker<2;++blocker) {
            clockTime=21;
            person0.Position()={-160,0}; person1.Position()={160,80};
            g_PlayerX=0;g_PlayerY=-400;
            if(blocker==0) {g_PlayerX=-120;g_PlayerY=0;}
            else person1.Position()={-120,0};
            auto &routine=residentRoutines[0];routine=ResidentRoutine{};
            routine.phase=5;routine.day=g_Life.calendarDay;routine.destination={-80,0};
            routine.route={{-80,0}};
            bool detoured=false,reached=false;
            for(int frame=0;frame<120 && !reached;++frame) {
                TickResident(0,person0,.1f);
                const auto p=person0.Position();
                Check(std::hypot(p.x+120,p.y)>=28,"NPC walked through a person");
                detoured|=std::fabs(p.y)>20;
                reached=std::hypot(p.x+80,p.y)<2;
            }
            Check(reached && detoured,"NPC did not reroute around a person");
        }
        clockTime=21;person0.Position()={-320,-360};
        g_PlayerX=-320;g_PlayerY=-320;residentRoutines[0]=ResidentRoutine{};
        TickResident(0,person0,.1f);
        Check(!residentRoutines[0].atHome,"NPC entered an occupied porch");
        g_PlayerX=0;g_PlayerY=0;
        for(int frame=0;frame<200 && !residentRoutines[0].atHome;++frame) TickResident(0,person0,.1f);
        Check(residentRoutines[0].atHome,"NPC did not retry after a blocked porch cleared");
        auto &orchardPerson=*g_Scene.Find(residents[5].name);
        orchardPerson.Position()={-60,355};
        auto &orchardRoutine=residentRoutines[5];orchardRoutine=ResidentRoutine{};
        orchardRoutine.phase=5;orchardRoutine.day=g_Life.calendarDay;
        orchardRoutine.destination={60,355};
        orchardRoutine.route=ResidentRoute(3,orchardPerson.Position(),orchardRoutine.destination,5);
        Check(!orchardRoutine.route.empty(),"Orchard route cannot bypass the trunk");
        bool orchardReached=false;
        for(int frame=0;frame<150 && !orchardReached;++frame) {
            TickResident(5,orchardPerson,.1f);
            Check(!game::TreeBlocks(orchardPerson.WorldPosition(),10),"NPC crossed a visible tree trunk");
            orchardReached=std::hypot(orchardPerson.Position().x-60,orchardPerson.Position().y-355)<2;
        }
        Check(orchardReached,"NPC could not finish a route around a tree");
        person0.Position()={-80,0};person1.Position()={80,0};
        for(int i=0;i<2;++i) {
            auto &r=residentRoutines[i];r=ResidentRoutine{};r.phase=5;r.day=g_Life.calendarDay;
            r.destination={i==0?80.f:-80.f,0};r.route={r.destination};
        }
        bool passed[2]={false,false};
        for(int frame=0;frame<250 && !(passed[0]&&passed[1]);++frame) {
            if(!passed[0]) TickResident(0,person0,.1f);
            if(!passed[1]) TickResident(1,person1,.1f);
            const auto a=person0.Position(),b=person1.Position();
            Check(std::hypot(a.x-b.x,a.y-b.y)>=28,"Opposing NPCs passed through each other");
            passed[0]=std::hypot(a.x-80,a.y)<2;passed[1]=std::hypot(b.x+80,b.y)<2;
        }
        Check(passed[0]&&passed[1],"Opposing NPCs deadlocked instead of passing around each other");
        std::puts("PASS: shared tree trunks, swept people collision and dynamic NPC detours");
        ResetWorld(); tutorialStage=8; tutorialPage=-1;
        for(int map : {0,1}) {
            Visit(map,-277.5f,125); Press('e');
            Check(interiorMap==map && doorFade>0,"Contextual E cannot enter a public building");
            TickEnvironment(.4f);
            Check(doorFade==0,"Door transition did not fade back in");
            Visit(map,-277.5f,175); Press(' ');
            Check(interiorMap==-1,"Space cannot exit the public building");
        }
        for(int i=0;i<static_cast<int>(sizeof(benches)/sizeof(benches[0]));++i) {
            Visit(benches[i].map,benches[i].point.x,benches[i].point.y-32);
            Press('e');Check(seatedBench==i,"A visible bench cannot be used with E");
            TickEnvironment(.4f);Press(' ');TickEnvironment(.4f);
            Check(seatedBench==-1 && seatBlend==0,"Bench cannot stand up with Space");
        }
        for(int i=0;i<4;++i) {
            Visit(inspectSpots[i].map,inspectSpots[i].point.x+35,inspectSpots[i].point.y);
            Check(NearbyInspectSpot()==i && TryEnvironmentInteract(),"Living-world inspection is inaccessible");
        }
        tutorialStage=0;tutorialPage=0;journal=false;
        Press('\t');Check(journal,"Tutorial cannot open objective panel");
        Press('\t');Check(!journal,"Tutorial objective panel cannot close");
        std::puts("PASS: contextual buildings, all eight benches, world inspections and tutorial objectives");
        ResetWorld();tutorialStage=1;tutorialPage=-1;
        const double introductionStart=g_Life.daySeconds;
        TickWorld(.5f);
        Check(g_Life.daySeconds>introductionStart && !ClockPauseReason(),
              "Introduction exploration still freezes the game clock");
        tutorialPage=0;
        const double dialogueStart=g_Life.daySeconds;
        TickWorld(.5f);
        Check(g_Life.daySeconds==dialogueStart && ClockPauseReason(),"Dialogue clock pause is inconsistent");
        tutorialPage=-1;g_LifeFrameSeconds=1;
        TickWorld(0);g_LifeFrameSeconds=-1;
        Check(g_Life.daySeconds==dialogueStart,"Render-only update double-counted active time");
        journal=true;TickWorld(.5f);
        Check(g_Life.daySeconds==dialogueStart,"Journal did not pause the clock");
        journal=false;g_LifeFrameSeconds=LifeElapsedForFrame(3.5);
        TickWorld(.05f);g_LifeFrameSeconds=-1;
        Check(std::fabs(g_Life.daySeconds-dialogueStart-2)<.001,"Slow active frames still freeze time");
        Check(LifeElapsedForFrame(10000)==2 && LifeElapsedForFrame(-1)==0,
              "Suspend/invalid elapsed time is not bounded");
        tutorialStage=8;interiorMap=0;TickWorld(.1f);
        Check(!ClockPauseReason(),"Interior exploration unexpectedly pauses time");
        interiorMap=-1;seatedBench=0;
        const double seatedStart=g_Life.daySeconds;TickWorld(.1f);
        Check(g_Life.daySeconds>seatedStart,"Bench seating unexpectedly pauses time");
        ResetEnvironment();
        std::puts("PASS: introduction/interior/seated clock, modal pauses and slow-frame time");
        ResetWorld();tutorialStage=1;tutorialPage=-1;
        game::Vector2 firstPositions[7];
        for(int i=0;i<7;++i) firstPositions[i]=g_Scene.Find(residents[i].name)->Position();
        for(int frame=0;frame<10;++frame) g_Scene.Update(.1f);
        for(int i=0;i<7;++i) {
            const auto p=g_Scene.Find(residents[i].name)->Position();
            Check(std::hypot(p.x-firstPositions[i].x,p.y-firstPositions[i].y)>3,
                  "NPC remains fixed before introduction completion");
        }
        tutorialPage=0;
        const auto pausePosition=g_Scene.Find(residents[0].name)->Position();
        g_Scene.Update(.5f);
        Check(g_Scene.Find(residents[0].name)->Position().x==pausePosition.x,
              "Introduction dialogue no longer pauses NPCs");
        tutorialPage=-1;Visit(0,95,-122);Press('e');
        Check(seatedBench==0,"Introduction E cannot sit on the town bench");
        TickEnvironment(.4f);Press(' ');TickEnvironment(.4f);
        Check(seatedBench==-1,"Introduction Space cannot leave the bench");
        Visit(0,-277.5f,125);Press('e');
        Check(interiorMap==0,"Introduction E cannot enter the hall");
        Visit(0,-277.5f,175);Press('e');
        Check(interiorMap==-1,"Introduction E cannot exit the hall");
        tutorialStage=8;progress[2].stage=1;
        Visit(1,-277.5f,125);Press('e');
        Check(interiorMap==1,"A nearby quest crate steals explicit E building entry");
        std::puts("PASS: first-session NPC movement, visible facilities and introduction seating/entry");
        ResetWorld();tutorialStage=8;tutorialPage=-1;
        homeEconomy.furniture=31;
        for(const auto &f:roomFurniture) {
            interiorMap=f.room;district=f.room;
            const auto o=RoomOrigin(f.room);
            Check(BodyBlocked({o.x+f.center.x,o.y+f.center.y}),"Detailed interior furniture has no collision");
            const game::Vector2 approach{o.x+f.center.x,o.y+f.center.y-f.half.y-14};
            Check(!BodyBlocked(approach),"Interior furniture inspection point is blocked");
            g_PlayerX=approach.x;g_PlayerY=approach.y;
            Check(TryEnvironmentInteract(true) && (std::string(notice)==f.text || std::string(f.mesh)=="room_bed"),
                  "Interior furniture cannot be inspected from the walking aisle");
        }
        interiorMap=-1;
        Press(27);if(confirmExit) Press('2');
        SpecialKeyInput(GLFW_KEY_F1,0,0);
        Check(helpOpen,"Consolidated F1 help cannot open");
        const double helpTime=g_Life.daySeconds;TickWorld(.5f);
        Check(g_Life.daySeconds==helpTime,"F1 help does not pause the game");
        SpecialKeyInput(GLFW_KEY_F1,0,0);Check(!helpOpen,"F1 help cannot close");
        std::puts("PASS: detailed furniture collision/inspection and consolidated help");
        ResetWorld();tutorialStage=8;tutorialPage=-1;
        auto &focusNpc=*g_Scene.Find(residents[1].name);
        const auto npcOriginal=focusNpc.Position();
        Visit(0,95,-122);focusNpc.Position()={110,-120};
        auto selected=FocusedInteraction();
        Check(selected.kind==InteractionKind::Npc && selected.index==1,
              "Nearest NPC does not win over a more distant bench");
        Press('e');Check(socialNpc==1,"E action differs from highlighted NPC");Press(27);
        Press(' ');Check(socialNpc==1,"Space action differs from E target");Press(27);
        focusNpc.Position()=npcOriginal;
        Check(FocusedInteraction().kind==InteractionKind::Bench,"Bench did not become the active target after NPC left");
        Press(' ');Check(seatedBench==0,"Highlighted bench did not execute seating");
        TickEnvironment(.4f);
        Check(FocusedInteraction().kind==InteractionKind::Stand,"Seated target is not stand-up");
        Press('e');TickEnvironment(.4f);
        Visit(0,-277.5f,125);
        Check(FocusedInteraction().kind==InteractionKind::Door,"Door selection is inconsistent");
        Press(' ');Check(interiorMap==0,"Space cannot execute selected door");
        const auto safeFocus=PersistentPlayerPosition();
        Check(SaveWorld() && LoadWorld() && interiorMap==-1 && g_PlayerX==safeFocus.x && g_PlayerY==safeFocus.y,
              "Target selection broke saved interior recovery");
        Check(FocusedInteraction().kind==InteractionKind::Door,"Load left a stale interaction target");
        helpOpen=true;Check(FocusedInteraction().kind==InteractionKind::None,"Paused modal still exposes a target");helpOpen=false;
        std::puts("PASS: nearest target, identical E/Space actions, modal clearing and reload selection");
        ResetWorld();tutorialStage=8;tutorialPage=-1;coins=120;
        interiorMap=2;
        Check(!BodyBlocked(RoomPoint(2,{-295,256.5f})),"An unpurchased table still blocks the empty home");
        interiorMap=-1;
        Visit(0,160,125);
        Check(FocusedInteraction().kind==InteractionKind::Shop,"Seed stand is not selectable");
        Press('e');Check(shopOpen==1,"Seed stand did not open its purchase menu");
        const double shoppingTime=g_Life.daySeconds;TickWorld(.5f);
        Check(g_Life.daySeconds==shoppingTime,"Shopping unexpectedly advances the life clock");
        Press(27);Check(shopOpen==-1,"Escape cannot close a shop");
        Check(SaveWorld() && CopyFileW(SavePath().c_str(),SavePath(L"shop-demo-save.txt").c_str(),FALSE),"Cannot create isolated shop playtest save");
        shopOpen=0;
        Check(BuyShopItem(0) && coins==96 && homeEconomy.Owns(1),"Furniture purchase did not debit wallet and furnish house");
        Check(!BuyShopItem(0) && coins==96,"Duplicate furniture purchase charged twice");
        Check(BuyShopItem(1) && BuyShopItem(2) && BuyShopItem(3) && BuyShopItem(4),"House furniture catalog cannot be purchased");
        Check(homeEconomy.furniture==31 && coins==19,"Furniture prices/ownership are inconsistent");
        Check(homeEconomy.FurnitureCount()==5,"Result screen furniture count is wrong");
        shopOpen=1;
        Check(BuyShopItem(1) && homeEconomy.squashSeeds==2 && coins==9,"Seed purchase failed");
        Check(!BuyShopItem(1) && coins==9 && homeEconomy.squashSeeds==2,"Insufficient funds changed purchase state");
        Check(SaveWorld(),"Economy save failed");
        homeEconomy=game::HomeEconomy{};coins=0;
        Check(LoadWorld() && coins==9 && homeEconomy.furniture==31 && homeEconomy.squashSeeds==2,"Purchased house/seed state did not reload");
        Check((homeEconomy.guideSteps&12)==12,"Purchase milestones did not survive save/reload");
        Visit(0,277.5f,125);Press('e');
        Check(interiorMap==2 && !BodyBlocked(RoomPoint(2,{-277.5f,180})),"Player home cannot be entered");
        Check(BodyBlocked(RoomPoint(2,{-295,256.5f})),"Purchased home table has no collision");
        const auto bedside=RoomPoint(2,{-150,251});
        g_PlayerX=bedside.x;g_PlayerY=bedside.y;
        Check(FocusedInteraction().label=="침대에서 쉬기","Bedside does not offer the shared rest interaction");
        g_Life.lastRestDay=-1;health=60;
        Press(' ');
        Check(g_Life.lastRestDay==g_Life.day && health==100,"Space at the bedside cannot rest and restore health");
        Check((LifeGuideMask()&24)==24,"House entry/furnishing did not complete guide milestones");
        Visit(0,277.5f,175);Press('e');Check(interiorMap==-1,"Player home cannot be exited");
        Visit(0,-95,-90);g_Life.plantedDay=-1;
        Check(LifeFarmAction() && homeEconomy.squashSeeds==1 && homeEconomy.plantedCrop==1,"Planting did not consume purchased seed");
        Check((LifeGuideMask()&32)!=0,"Planting did not complete the first-play guide");
        g_Life.Advance(120);Check(LifeFarmAction(),"Purchased crop cannot be watered");
        g_Life.Advance(240);const int cropBalance=coins;
        Check(LifeFarmAction() && coins==cropBalance+12 && homeEconomy.plantedCrop==-1,"Purchased squash did not yield its sale value");
        Check(LifeFarmAction(),"Second crop planting failed");
        g_Life.Advance(120);Check(LifeFarmAction(),"Second watering failed");
        g_Life.Advance(240);
        const int beforeDonation=coins;
        Press('g');
        Check(coins==beforeDonation && homeEconomy.mealCrop==1 && !homeEconomy.MealReady(g_Life.day),"Donation did not reserve tomorrow's supper");
        Check(LoadWorld() && homeEconomy.mealCrop==1,"Meal invitation lost on reload");
        Visit(1,-277.5f,125);Press('e');Visit(1,-295,218);Press('e');
        Check(homeEconomy.mealsServed==0,"Meal served on donation day");
        g_Life.Advance(120);Press('e');Press('e');
        Check(homeEconomy.mealsServed==1 && homeEconomy.mealCrop==-1,"Meal was missed or served twice");
        Check(LoadWorld() && homeEconomy.mealsServed==1,"Supper memory lost on reload");
        Check(homeEconomy.rememberedDish==1,"Cook forgot the shared dish after reload");
        const auto cookPosition=ActorPosition(residents[kitchenResident].name,{0,0});
        district=1;g_PlayerX=cookPosition.x;g_PlayerY=cookPosition.y;
        helpOpen=true;TickWorld(.01f);
        Check(greetingResident<0,"Cook interrupted another screen");helpOpen=false;
        TickWorld(.01f);
        Check(greetingResident==kitchenResident && std::string(greetingLine)==SupperGreeting(1) && homeEconomy.rememberedDish<0,"Cook did not initiate the remembered supper greeting");
        Press(' ');TickWorld(.01f);
        Check(greetingResident<0 && LoadWorld() && homeEconomy.rememberedDish<0,"Greeting repeated or was rearmed by load");
        Check(std::string(SupperGreeting(0)).find("뭇국")!=std::string::npos,"Radish meal greeting missing");
        Visit(0,-95,-90);
        homeEconomy.radishSeeds=homeEconomy.squashSeeds=0;
        Check(!LifeFarmAction() && g_Life.plantedDay==-1,"Empty seed stock still planted for free");
        shopOpen=1;coins=50;homeEconomy.squashSeeds=99;
        Check(!BuyShopItem(1) && coins==50,"Seed stock limit was not enforced");
        homeEconomy.squashSeeds=0;
        const auto economyDirectory=g_SaveDirectory;g_SaveDirectory+=L"/not-a-directory/missing";
        Check(!BuyShopItem(1) && coins==50 && homeEconomy.squashSeeds==0,"Failed save did not roll back purchase");
        g_SaveDirectory=economyDirectory;
        std::ifstream economyFile(SavePath().c_str());
        const std::string economySave((std::istreambuf_iterator<char>(economyFile)),{});economyFile.close();
        const auto economyOffset=economySave.find("ECONOMY1");
        Check(economyOffset!=std::string::npos,"Economy save section missing");
        std::ofstream legacyEconomy(SavePath().c_str());legacyEconomy<<economySave.substr(0,economyOffset);legacyEconomy.close();
        Check(LoadWorld() && homeEconomy.furniture==0 && homeEconomy.radishSeeds==3,"Legacy save did not receive starter seed migration");
        const int stableWallet=coins;
        std::ofstream invalidEconomy(SavePath().c_str());invalidEconomy<<economySave.substr(0,economyOffset)<<"ECONOMY1 -1 0 0 -1 0\n";invalidEconomy.close();
        Check(!LoadWorld() && coins==stableWallet,"Invalid economy section mutated live state");
        game::HomeEconomy legacyGuide;
        std::istringstream oldEconomy("3 0 0 -1 0");
        Check(legacyGuide.Read(oldEconomy) && legacyGuide.guideSteps==0,"Old economy saves require a guide trailer");
        std::istringstream invalidGuide("3 0 0 -1 0 WELCOME1 64");
        Check(!legacyGuide.Read(invalidGuide) && legacyGuide.guideSteps==0,"Invalid guide progress mutated economy");
        shopOpen=-1;
        std::puts("PASS: shops, wallet debit, duplicate/stock guards, furnishing, planting, harvest, migration and rollback");
        const auto music=game::GameAudio::ComposeMusic();
        Check(music.size()==22050*24 && music.front()==0 && std::abs(music.back())<8,
              "Original BGM duration/loop boundary is invalid");
        Check(*std::max_element(music.begin(),music.end())>1000 &&
              *std::max_element(music.begin(),music.end())<32000,"BGM is silent or clipped");
        for(int cue=0;cue<5;++cue) {
            const auto effect=game::GameAudio::ComposeEffect(static_cast<game::SoundCue>(cue));
            Check(effect.size()==22050 && effect.front()==0 && effect.back()==0 &&
                  *std::max_element(effect.begin(),effect.end())>1000,"Action effect is silent or has no fade");
        }
        const auto soundTime=g_Life.daySeconds;
        Press('m');Check(g_Audio.IsMuted(),"M cannot mute audio");
        Press('m');Check(!g_Audio.IsMuted() && g_Life.daySeconds==soundTime,"M cannot restore sound without advancing game time");
        std::puts("PASS: first-play progress persistence, result replay and original BGM/effect synthesis");
        {
        ResetWorld();tutorialStage=8;tutorialPage=-1;
        coins=37;homeEconomy.furniture=1;g_PlayerX=65;g_PlayerY=20;
        Check(SaveWorld(),"Cannot checkpoint normal progress for presentation test");
        const auto normalDirectory=g_SaveDirectory;
        SpecialKeyInput(GLFW_KEY_F2,0,0);
        const double menuClock=g_Life.daySeconds;TickWorld(.5f);
        Check(demoMenuOpen && g_Life.daySeconds==menuClock && !demoActive,
              "Presentation menu advances time or starts a demo before selection");
        Press('2');
        Check(demoActive && !demoMenuOpen && shopOpen==1 && g_SaveDirectory!=normalDirectory,
              "F2 seed-shop preset did not isolate presentation progress");
        const auto readNormal=[&]() {
            std::ifstream file((normalDirectory+L"/one_month_world.txt").c_str());
            return std::string((std::istreambuf_iterator<char>(file)),{});
        };
        const auto normalCheckpoint=readNormal();
        Press('1');Check(coins==174 && homeEconomy.radishSeeds==9,"Presentation seed purchase is not playable");
        Check(StartPresentation(3),"Cannot jump from shop to harvest presentation");
        Press(' ');Check(g_Life.harvests==1 && coins==192,"Presentation crop cannot be harvested with Space");
        Check(SaveWorld() && LoadWorld(),"Presentation harvest cannot save/reload");
        Check(StartPresentation(4) && shopOpen==0,"Furniture shop preset failed");
        Press('3');Check(coins==170 && homeEconomy.Owns(4),"Presentation furniture cannot be purchased");
        Check(StartPresentation(5) && interiorMap==2 && homeEconomy.furniture==31,"Furnished house preset failed");
        const auto demoBed=RoomPoint(2,{-150,251});g_PlayerX=demoBed.x;g_PlayerY=demoBed.y;health=55;
        Press(' ');Check(health==100 && g_Life.lastRestDay==g_Life.day,"Presentation bed rest failed");
        Check(StartPresentation(6) && clockTime==22,"Night presentation does not use the game clock");
        Press(' ');Check(seatedBench==0,"Night presentation cannot use the bench");
        Check(StartPresentation(7) && g_Life.callPending && homeEconomy.FurnitureCount()==5,
              "Monthly result presentation failed");
        Check(SaveWorld() && LoadWorld() && g_Life.callPending && g_Life.stableDays==12,
              "Monthly result presentation does not pass production save validation");
        Check(StartPresentation(1) && !ClockPauseReason() && tutorialStage==8,"Exploration preset did not skip the introduction");
        SpecialKeyInput(GLFW_KEY_F2,0,0);Press('8');
        Check(g_Life.day==2 && !demoMenuOpen,"Presentation next-day shortcut failed");
        Check(readNormal()==normalCheckpoint,"Presentation autosave or reset overwrote normal progress");
        const auto validOriginal=demoOriginalDirectory;
        demoOriginalDirectory+=L"/missing";
        const auto demoDirectory=g_SaveDirectory;
        Check(!RestoreNormalPlay() && demoActive && demoMenuOpen && g_SaveDirectory==demoDirectory,
              "Failed presentation restore lost the isolated session");
        demoOriginalDirectory=validOriginal;
        Press('9');
        Check(!demoActive && !demoMenuOpen && g_SaveDirectory==normalDirectory && coins==37 &&
              homeEconomy.furniture==1 && g_PlayerX==65 && g_PlayerY==20,
              "Exiting presentation did not restore normal progress");
        Check(readNormal()==normalCheckpoint,"Restoring presentation rewrote normal progress");
        g_SaveDirectory+=L"/missing-parent/missing-child";
        Check(!StartPresentation(1) && !demoActive && coins==37,"Failed presentation setup mutated normal play");
        g_SaveDirectory=normalDirectory;
        std::puts("PASS: F2 presets, interactive demo actions, next day, isolated autosaves and safe normal restoration");
        titleOpen=true;titleHasSave=true;titleSelection=0;
        preferencesDirectory=g_SaveDirectory;
        SpecialKeyInput(GLFW_KEY_F1,0,0);
        Check(titleSettings,"Title settings did not open");
        const bool oldEffects=postFx, oldPrompts=keepPrompts;
        Press('p');Press('i');
        postFx=oldEffects;keepPrompts=oldPrompts;
        ReadPreferences();
        Check(postFx!=oldEffects && keepPrompts!=oldPrompts,"Settings did not survive reload");
        Press('p');Press('i');Press(27);
        Check(!titleSettings && titleOpen,"Settings exit did not return to title");
        const auto titleClock=g_Life.daySeconds;TickWorld(.5f);
        Check(g_Life.daySeconds==titleClock && ClockPauseReason(),"Title screen does not pause gameplay");
        SpecialKeyInput(GLFW_KEY_F8,0,0);Check(!confirmReset,"Title input reached gameplay reset");
        Press(' ');Check(!titleOpen && coins==37,"Title Continue did not preserve loaded progress");
        titleOpen=true;Press('2');
        Check(titleConfirmNew && coins==37,"Title New Game overwrites progress without confirmation");
        Press(27);Check(titleOpen && !titleConfirmNew && coins==37,"Title new-game cancellation failed");
        Press('3');Check(!titleOpen && demoFromTitle && demoMenuOpen,"Title cannot open presentation menu");
        Press(27);Check(titleOpen && !demoFromTitle && !demoMenuOpen,"Presentation cancel cannot return to title");
        Press('3');Press('5');Check(demoActive && interiorMap==2,"Title cannot start furnished-house demo");
        SpecialKeyInput(GLFW_KEY_F2,0,0);Press('9');
        Check(titleOpen && !demoActive && !demoFromTitle && coins==37,"Presentation restore does not return to title with normal progress");
        Press('2');Press('1');
        Check(!titleOpen && !titleConfirmNew && tutorialStage==0 && tutorialPage==0 && coins==0,
              "Confirmed title New Game does not begin the introduction");
        Check(GetFileAttributesW(SavePath(L"one_month_world.backup.txt").c_str())!=INVALID_FILE_ATTRIBUTES,
              "Title New Game did not back up the existing save");
        std::puts("PASS: title pause, continue, new-game confirmation/backup and presentation return");
        }
        const auto mapCenter=game::ProjectMinimap({120,-300},{120,-300});
        Check(mapCenter.offset.x==0 && mapCenter.offset.y==0 && !mapCenter.edge,"Minimap does not keep player centred");
        const auto mapNorth=game::ProjectMinimap({0,0},{0,200});
        Check(mapNorth.offset.y<0 && mapNorth.offset.x==0,"Minimap north is inverted");
        const auto mapFar=game::ProjectMinimap({-2000,-1700},{2000,1700});
        Check(mapFar.edge && std::fabs(mapFar.offset.x)<=68.001f && std::fabs(mapFar.offset.y)<=46.001f && mapFar.offset.x>0 && mapFar.offset.y<0,
              "Distant mission/house icon escapes the minimap");
        const auto movingHome=game::ProjectMinimap({100,125},{277.5f,125});
        Check(movingHome.offset.x>0 && movingHome.offset.y==0,"Home icon does not track player-relative world position");
        game::CameraZoom zoom;
        Check(zoom.current == 1.5f && zoom.target == 1.5f, "Default camera does not magnify 1.5x");
        zoom.Scroll(1);
        Check(zoom.target > zoom.current && zoom.current == 1.5f,
              "Wheel up must request smooth zoom in");
        zoom.Update(.016f);
        Check(zoom.current > 1.5f && zoom.current < zoom.target,
              "Zoom jumped instead of smoothing");
        zoom.Scroll(10000);
        for (int i = 0; i < 120; ++i)
        {
            zoom.Update(1.f / 60);
        }
        Check(zoom.target == game::CameraZoom::Maximum &&
                  std::abs(zoom.current - zoom.target) < .001f,
              "Maximum zoom failed");
        zoom.Scroll(-10000);
        for (int i = 0; i < 120; ++i)
        {
            zoom.Update(1.f / 60);
        }
        Check(zoom.target == game::CameraZoom::Minimum &&
                  std::abs(zoom.current - zoom.target) < .001f,
              "Minimum zoom failed");
        game::CameraZoom a, b;
        a.Scroll(3);
        b.Scroll(3);
        a.Update(1);
        for (int i = 0; i < 60; ++i)
        {
            b.Update(1.f / 60);
        }
        Check(std::abs(a.current - b.current) < .0001f, "Zoom smoothing depends on frame rate");
        std::printf(
            "PASS: continuous world, legacy saves, boundaries and smooth bounded camera (%d "
            "checks total)\n",
            checks);
        return 0;
    }
    catch (const std::exception &error)
    {
        std::fprintf(stderr, "FAIL after %d checks: %s\n", checks, error.what());
        return 1;
    }
}

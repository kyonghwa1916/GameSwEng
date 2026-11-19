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

void WalkTo(float x, float y)
{
    int frames = 0;
    while (std::hypot(g_PlayerX - x, g_PlayerY - y) > 3 && frames++ < 1200)
    {
        keys['a'] = g_PlayerX > x + 2;
        keys['d'] = g_PlayerX < x - 2;
        keys['s'] = g_PlayerY > y + 2;
        keys['w'] = g_PlayerY < y - 2;
        g_Scene.Update(1.f / 60);
    }
    std::fill(std::begin(keys), std::end(keys), false);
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
        if (acceptedQuest >= 0 || readQuest >= 0 || memoryView >= 0)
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

void CompleteQuest(int q, int choice)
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
    SelectQuestAtNpc(q, q);
    Check(progress[q].stage == 3, "Quest report did not complete");
    const int beforeCoins = coins;
    FinishRequest(q);
    Check(coins == beforeCoins, "Repeated report duplicated rewards");
}
} // namespace

int main()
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
        ResetWorld();

        // The first chapter is played with actual key handling, movement, collision and warps.
        ReadTutorial();
        Check(tutorialStage == 1, "Opening did not lead to exploration");
        Press(' ');
        Check(tutorialPage == -1, "Distant interaction advanced tutorial");
        for (int stage = 1; stage <= 5; ++stage)
        {
            Check(tutorialStage == stage, "Unexpected tutorial stage");
            WalkTo(TutorialX(), TutorialY());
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
        WalkTo(TutorialX(), TutorialY());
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
        Visit(0, -485, 200);
        keys['d'] = keys['w'] = true;
        g_Scene.Update(.05f);
        Check(g_PlayerX < -480 && g_PlayerY > 200,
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
        Press('1');
        Check(!g_Life.callPending, "Settlement call could not be acknowledged");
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
        memoryView = pendingChoice = -1;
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
        Check(saveTag == "ONEMONTH2",
              "New world did not write the versioned global-coordinate save");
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

// Read-only presentation of existing actors and life state. No game coordinates,
// collision footprints, schedules, interactions or save data are changed here.
void DrawStylizedVillage()
{
    std::vector<game::ArtInstance> scene;
    game::Vector2 origin{};
    auto add = [&](const std::string &name,
                   float x,
                   float y,
                   float z = 0,
                   float sx = 1,
                   float sy = 1,
                   float sz = 1) -> game::ArtInstance &
    {
        game::ArtInstance i;
        i.mesh = name;
        i.x = x + origin.x / 100;
        i.y = y + origin.y / 100;
        i.z = z;
        i.sx = sx;
        i.sy = sy;
        i.sz = sz;
        scene.push_back(i);
        return scene.back();
    };
    // Non-playable terrain apron continues beyond the fenced, finite walkable world.
    add("ground", 0, 0, 0, 100, 100, 1);
    for (int map = 0; map < 5; ++map)
    {
        origin = game::RegionOrigin(map);
        auto &land = add("grass_patch", 0, 0, .006f, 12.2f, 9.4f, 1);
        const float greens[][3] = {{1, 1, 1},
                                   {1.02f, .97f, .92f},
                                   {.93f, 1.02f, 1},
                                   {.94f, 1.05f, .95f},
                                   {1.05f, 1, .88f}};
        land.r = greens[map][0];
        land.g = greens[map][1];
        land.b = greens[map][2];
        add("path", 0, 0, .018f, 11.8f, .76f, 1);
        add("path", 0, 0, .019f, .76f, 8.8f, 1);
        // Broad meadow pigment islands and generous clear lanes, never a noisy carpet.
        for (int side : {-1, 1})
        {
            add("grass_patch", side * 3.2f, -2.5f, .014f, 4.1f, 2.8f, 1);
            add("path", side * 1.6f, -3.35f, .02f, 3.2f, .30f, 1);
            for (int k = 0; k < 3; ++k)
            {
                add("bush", side * (4.6f + k * .36f), -3.85f, 0, .8f, .9f, .8f);
                add("flowers", side * (1.6f + k * .33f), -1.6f, 0, .6f, .6f, .6f);
                add("rock", side * (5.1f + k * .22f), 1.0f + k * .12f, 0, .6f, .7f, .7f);
            }
        }
        // Exactly the existing solid footprints: west [-480,-75], east [75,480], Y [155,305].
        auto drawRoom=[&](int room,float shift) {
            origin.x+=shift;
            add("room_floor",-2.775f,2.30f);
            auto &walls=add("room_walls",-2.775f,2.30f);
            walls.r=room!=1?.86f:1.06f;walls.g=room!=1?1.04f:1.f;walls.b=room!=1?.91f:.86f;
            if(room!=2 || homeEconomy.Owns(4)) add("room_rug",-2.775f,1.94f);
            for(const auto &f:roomFurniture) if(f.room==room && RoomFurnitureVisible(f)) add(f.mesh,f.center.x/100,f.center.y/100);
            if(room==1 && homeEconomy.mealCrop>=0) {
                if(homeEconomy.MealReady(g_Life.day)) {
                    for(float x:{-3.18f,-2.91f}) add(homeEconomy.mealCrop ? "squash_soup" : "radish_soup",x,2.56f,.575f);
                } else add(homeEconomy.mealCrop ? "squash" : "radish",-2.96f,2.56f,.56f,.38f,.38f,.38f);
            }
            add("room_window",-2.8f,3.02f,.68f);
            if(room!=2) add("flowers",-4.2f,2.78f,.85f,.35f,.35f,.35f);
            if(room!=2 || homeEconomy.Owns(8)) add("lamp",-1.02f,2.5f,0,.5f,.5f,.65f);
            add("marker",-2.775f,1.65f,.03f,.25f,.25f,.25f);
            origin.x-=shift;
        };
        if(interiorMap==map && map<2) drawRoom(map,0);
        else add(map==0?"hall":"shop",-2.775f,1.55f);
        if(map==0 && interiorMap==2) drawRoom(2,555);
        if(map==0 || map==1) {
            auto &door=add("marker",-2.775f,1.25f,.03f,.32f,.32f,.32f);
            door.r=.5f;door.g=1.1f;door.b=.7f;
            add("sign",-2.775f,1.05f,0,.65f,.65f,.65f);
        }
        auto &east = add(map == 4 ? "hall" : "shop", 2.775f, 1.55f);
        if(map==0 && interiorMap==2) east.sx=east.sy=east.sz=.001f;
        east.r = map == 1 ? 1.05f : .98f;
        east.g = map == 1 ? .93f : 1.03f;
        east.b = .95f;
        for (int i = 0; i < 7; ++i)
        {
            if (residents[i].map != map)
            {
                continue;
            }
            const auto h = residentHomes[i].house;
            auto &house = add("house", h.x / 100, h.y / 100);
            house.r = 1 + (i % 3 - 1) * .035f;
            house.g = 1 + (i % 2) * .035f;
            add("path", h.x / 100, -3.12f, .022f, .35f, .50f, 1);
            add("flowers", h.x / 100 - .8f, h.y / 100 + .15f, 0, .8f, .8f, .8f);
            add("bush", h.x / 100 + .80f, h.y / 100 + .32f, 0, .8f, .8f, .8f);
            const auto p = ActorPosition(residents[i].name, {residents[i].x, residents[i].y});
            auto &person =
                add("npc" + std::to_string(i), (p.x - origin.x) / 100, (p.y - origin.y) / 100);
            static game::Vector2 previous[7];
            static float headings[7] = {};
            const auto before = previous[i];
            if (npcWalking[i] && std::hypot(p.x - before.x, p.y - before.y) > .02f)
            {
                headings[i] = std::atan2(p.x - before.x, -(p.y - before.y));
            }
            previous[i] = p;
            person.yaw = headings[i];
            person.walk = npcWalking[i] ? 1.f : 0.f;
            if(i==greetingResident) {
                person.yaw=std::atan2(g_PlayerX-p.x,p.y-g_PlayerY);
                person.walk=0;
            }
            person.phase = static_cast<float>(glfwGetTime()) * 9 * residentMovement[i].speed / 42.f + i;
            if (g_Life.residents[i].generation > 0)
            {
                person.r = .96f;
                person.g = 1.035f;
                person.b = 1.04f;
            }
        }
        for (int i = 0; i < 4; ++i)
        {
            add("marker", warpX[i] / 100, warpY[i] / 100);
        }
        if (map == 0)
        {
            add("sign",1.6f,1.45f,0,.6f,.6f,.6f);
            add("sign",2.775f,1.05f,0,.6f,.6f,.6f);
            add("clock", 0, 2.6f);
            if (tutorialStage >= 8)
            {
                const bool growing = g_Life.plantedDay >= 0;
                const bool ready =
                    growing && g_Life.day - g_Life.plantedDay >= 3 && g_Life.waterings >= 2;
                add(g_Life.wateredDay == g_Life.day ? "soil_wet" : "soil",
                    kLifeFarm.x / 100,
                    kLifeFarm.y / 100);
                if (growing)
                {
                    for (int row = 0; row < 2; ++row)
                    {
                        for (int col = 0; col < 4; ++col)
                        {
                            add(ready ? (homeEconomy.plantedCrop==1?"squash":"radish") : "sprout",
                                kLifeFarm.x / 100 - .30f + col * .20f,
                                kLifeFarm.y / 100 - .1f + row * .2f,
                                .1f,
                                .58f,
                                .58f,
                                .58f);
                        }
                    }
                }

            }
            add("bench", kLifeHome.x / 100, kLifeHome.y / 100);
            add("sign", -.75f, 2.15f, 0, .75f, .75f, .75f);
        }
        if (map == 1)
        {
            add("bench", 2.65f, 1.05f);
            add("crate", -3.0f, 1.05f);
            add("crate", -3.55f, 1.05f, 0, .7f, .7f, .7f);
            add("flowers", 2.1f, 1.1f, 0, .8f, .8f, .8f);
        }
        if (map == 2)
        {
            add("bench", -2.2f, 1.05f);
            add("crate", -3, 1.05f);
            add("water", 0, -4.5f, .02f, 10.8f, .32f, 1);
        }
        if (map == 3)
        {
            add("bench", 2.7f, 1.05f);
        }
        if (map == 4 || map == 2)
        {
            for (int bed = 0; bed < 3; ++bed)
            {
                add("soil", -3.7f + bed * 1.1f, -.9f, 0, 1.05f, 1.25f, 1);
                for (int row = 0; row < 2; ++row)
                {
                    for (int col = 0; col < 3; ++col)
                    {
                        add(bed == 0   ? "grain"
                            : bed == 1 ? "squash"
                                       : "radish",
                            -4.0f + bed * 1.1f + col * .3f,
                            -1.02f + row * .25f,
                            .1f,
                            .55f,
                            .55f,
                            .55f);
                    }
                }
            }
        }
        for (int i = 0; i < 7; ++i)
        {
            const auto *step = CurrentStep(i);
            const auto *actor = g_Scene.Find("quest-object-" + std::to_string(i));
            if (step && step->npc < 0 && step->map == map && actor && actor->IsVisible())
            {
                const auto p = actor->WorldPosition();
                add(i == 0             ? "sign"
                    : i == 3 || i == 6 ? "lamp"
                                       : "crate",
                    (p.x - origin.x) / 100,
                    (p.y - origin.y) / 100,
                    0,
                    .65f,
                    .65f,
                    .65f);
            }
        }
        for (int x = -4; x <= 4; x += 2)
        {
            add("lamp", static_cast<float>(x), .58f, 0, .65f, .65f, .65f);
        }
    }
    origin = {};
    for(const auto &tree:game::WorldTrees())
    {
        auto &t=add("tree",tree.position.x/100,tree.position.y/100,0,tree.sx,tree.sy,tree.sz);
        t.yaw=tree.yaw;
    }
    add("path", 0, 0, .021f, 42, .76f, 1);
    add("path", 0, 0, .022f, .76f, 36, 1);
    // Meadow lanes join the old roads without changing any existing building lot.
    for (int side : {-1, 1})
    {
        add("path", 0, side * 12.f, .021f, 28, .52f, 1);
        add("path", side * 14.f, 0, .021f, .52f, 24, 1);
        for (int other : {-1, 1})
        {
            add("grass_patch", side * 10.f, other * 8.f, .008f, 6, 4, 1);
            add("bench", side * 10.f, other * 8.f, 0);
            for (int n = 0; n < 4; ++n)
            {
                add("flowers", side * (9.f + n * .35f), other * 8.6f, 0, .85f, .85f, .8f);
                add("bush", side * (10.7f + n * .4f), other * 9.f, 0, 1, 1, 1);
            }
        }
    }
    for (int side : {-1, 1})
    {
        for (int n = -9; n <= 9; ++n)
        {
            auto &fence = add("boundary_fence", side * 21.3f, n * 2.f);
            fence.yaw = 1.5707963f;
        }
        for (int n = -10; n <= 10; ++n)
        {
            add("boundary_fence", n * 2.f, side * 18.3f);
        }
    }
    auto &player = add("player", g_PlayerX / 100, g_PlayerY / 100);
    player.yaw = seatBlend>0 ? 0 : playerHeading;
    if(greetingResident>=0) {
        const auto cook=ActorPosition(residents[greetingResident].name,{residents[greetingResident].x,residents[greetingResident].y});
        player.yaw=std::atan2(cook.x-g_PlayerX,g_PlayerY-cook.y);
    }
    player.sit = seatBlend;
    player.walk = playerWalking && seatBlend==0 ? 1.f : 0.f;
    player.phase = playerWalkPhase;
    if(interiorMap<0 && greetingResident<0) {
    // A distant, camera-relative sky body uses the same continuous clock as shadows.
    const float skyAngle=(clockTime-6)*3.14159265f/12;
    const bool night=std::sin(skyAngle)<0;
    const float skySign=night?-1.f:1.f;
    const float skySize=(std::max)(.001f,.65f*(std::min)(1.f,std::fabs(std::sin(skyAngle))*8));
    auto &sky=add(night?"moon":"sun",g_PlayerX/100+std::cos(skyAngle)*skySign*3.5f,
                  g_PlayerY/100-1.5f,1.3f+std::fabs(std::sin(skyAngle))*1.7f,skySize,skySize,skySize);
    sky.glow=1;sky.r=night?.72f:1.f;sky.g=night?.81f:.81f;sky.b=night?1.f:.32f;
    }
    g_StylizedRenderer.Render(scene,
                              g_SceneFramebuffer,
                              kWindowWidth,
                              kWindowHeight,
                              g_PlayerX / 100,
                              g_PlayerY / 100,
                              clockTime,
                              rain,interiorMap>=0?(interiorMap!=2 || homeEconomy.Owns(8)?.8f:.35f):0.f);
}

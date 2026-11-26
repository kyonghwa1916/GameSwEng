// Scene composition is the bridge between legacy quest state and reusable Actor types.
// Geometry inside each actor is local. Characters, props, labels and UI panels have independent
// nodes.
using game::Actor;
using game::FunctionalActor;
using game::RenderPass;
using game::Vector2;

Actor &AddPixelActor(Actor &parent,
                     const std::string &name,
                     Vector2 position,
                     int layer,
                     std::function<void()> draw,
                     FunctionalActor::UpdateFunction update = {},
                     RenderPass pass = RenderPass::World,
                     bool depth = false)
{
    std::unique_ptr<Actor> actor(new FunctionalActor(
        name,
        [draw](const Actor &self)
        {
            const Vector2 previous = g_DrawOrigin;
            g_DrawOrigin = self.WorldPosition();
            draw();
            g_DrawOrigin = previous;
        },
        update));

    actor->Position() = position;
    actor->layer = layer;
    actor->pass = pass;
    actor->sortByDepth = depth;
    return parent.AddChild(std::move(actor));
}

void AddWorldText(Actor &parent,
                  const std::string &name,
                  Vector2 offset,
                  std::function<const char *()> text,
                  std::function<Color()> color)
{
    std::unique_ptr<Actor> actor(new FunctionalActor(
        name,
        [text, color](const Actor &self)
        {
            const auto p = self.Parent()->WorldPosition();
            const auto offset = self.Position();
            const float height = self.Parent()->Name().find("resident-home-") == 0 ? 1.98f
                                 : self.Parent()->Name().find("building-") == 0
                                     ? 2.7f
                                     : offset.y / 100 + .63f;
            const auto screen = g_StylizedRenderer.Project(p.x / 100, p.y / 100, height);
            DrawText(screen[0] + offset.x / 640, screen[1], text(), color(),300,1,26,true);
        }));

    actor->Position() = offset;
    actor->pass = RenderPass::Overlay;
    actor->layer = 0;
    parent.AddChild(std::move(actor));
}

void DrawPlayerActor(const Actor &actor)
{
    const auto p = actor.WorldPosition();
    Person(p.x,
           p.y,
           playerFlash > 0 ? paper : Color{.70f, .22f, .28f},
           keys['w'] || keys['a'] || keys['s'] || keys['d']);
}

Actor &AddCachedPixelActor(Actor &parent,
                           const std::string &name,
                           Vector2 position,
                           int layer,
                           std::function<void()> draw,
                           FunctionalActor::UpdateFunction update = {},
                           RenderPass pass = RenderPass::World,
                           bool depth = false)
{
    std::string geometryName = name;
    if (name.find("lamp-") == 0)
    {
        geometryName = "lamp";
    }
    if (name.find("tree-") == 0)
    {
        geometryName = "tree";
    }
    if (name.find("building-") == 0)
    {
        geometryName = "building";
    }
    if (name.find("warp-") == 0)
    {
        geometryName = "warp";
    }
    const auto &mesh = g_MeshCache.Get(g_GeometryRevision + parent.Name() + "/" + geometryName,
                                       [draw]()
                                       {
                                           return CaptureMesh(draw);
                                       });
    const game::RectMesh *sharedMesh = &mesh;
    return AddPixelActor(
        parent,
        name,
        position,
        layer,
        [sharedMesh]()
        {
            DrawMesh(*sharedMesh);
        },
        update,
        pass,
        depth);
}

void CreateDistrictActors(Actor &parent, int map)
{
    const Color floors[] = {{.09f, .14f, .20f},
                            {.17f, .11f, .18f},
                            {.06f, .16f, .21f},
                            {.12f, .19f, .15f},
                            {.20f, .15f, .12f}};
    const Color floor = floors[map];
    AddCachedPixelActor(parent,
                        "terrain",
                        {},
                        -100,
                        [floor]()
                        {
                            DrawBox(0, 0, 610, 470, floor);
                            for (int y = -440; y < 460; y += 32)
                            {
                                for (int x = -600; x < 610; x += 48)
                                {
                                    Color c = floor;
                                    const float n = ((x / 48 + y / 32) & 1) ? .025f : 0;
                                    c.r += n;
                                    c.g += n;
                                    c.b += n;
                                    DrawBox((float)x, (float)y, 23, 15, c);
                                    if ((x / 48 + y / 32) % 7 == 0)
                                    {
                                        DrawBox(x + 8.f, y + 3.f, 4, 1, {.25f, .29f, .31f});
                                    }
                                }
                            }
                        });

    AddCachedPixelActor(parent,
                        "roads",
                        {},
                        -90,
                        [map]()
                        {
                            DrawBox(0, 0, 590, 38, {.25f, .27f, .31f});
                            DrawBox(0, 0, 38, 440, {.25f, .27f, .31f});
                            DrawBox(0, 32, 590, 2, paper);
                            DrawBox(0, -32, 590, 2, paper);
                            if (map == 0)
                            {
                                DrawBox(0, 12, 590, 2, ink);
                                DrawBox(0, -12, 590, 2, ink);
                            }
                        });

    AddCachedPixelActor(parent,
                        "building-west",
                        {-270, 0},
                        -80,
                        [floor]()
                        {
                            BuildingPixels(0, floor);
                        });
    AddCachedPixelActor(parent,
                        "building-east",
                        {270, 0},
                        -80,
                        [floor]()
                        {
                            BuildingPixels(0, floor);
                        });

    Actor *west = parent.Find("building-west");
    west->blocksMovement = true;
    west->boundsMin = {-210, 155};
    west->boundsMax = {195, 305};

    Actor *east = parent.Find("building-east");
    east->blocksMovement = true;
    east->boundsMin = {-195, 155};
    east->boundsMax = {210, 305};

    if (map == 0)
    {
        AddCachedPixelActor(parent,
                            "clock-tower",
                            {0, 260},
                            -70,
                            []()
                            {
                                DrawBox(0, -2, 25, 74, ink);
                                DrawBox(0, 0, 19, 70, {.37f, .34f, .27f});
                                DrawBox(0, 62, 25, 22, ink);
                                DrawBox(0, 62, 19, 16, paper);
                                DrawBox(0, 68, 2, 6, ink);
                                DrawBox(6, 62, 6, 2, ink);
                            });
    }

    if (map == 1)
    {
        AddCachedPixelActor(parent,
                            "neon-sign",
                            {270, 303},
                            -70,
                            []()
                            {
                                DrawBox(0, 0, 110, 10, {1.4f, .22f, .55f});
                            });
    }

    if (map == 2)
    {
        AddCachedPixelActor(parent,
                            "waterfront",
                            {0, -455},
                            -70,
                            []()
                            {
                                DrawBox(0, 0, 610, 16, {.05f, .25f, .34f});
                                for (int x = -580; x < 590; x += 45)
                                {
                                    DrawBox((float)x, 4, 12, 2, {.17f, .46f, .50f});
                                }
                            });
    }

    if (map == 3)
    {
        for (int x = -480; x <= 480; x += 160)
        {
            AddCachedPixelActor(parent,
                                "tree-" + std::to_string(x),
                                {(float)x, 322},
                                -70,
                                []()
                                {
                                    DrawBox(0, 13, 5, 13, {.23f, .14f, .10f});
                                    DrawBox(0, 29, 21, 12, {.13f, .34f, .23f});
                                    DrawBox(0, 45, 13, 6, {.25f, .48f, .29f});
                                });
        }
    }

    for (int x = -450; x <= 450; x += 150)
    {
        AddCachedPixelActor(parent,
                            "lamp-" + std::to_string(x),
                            {(float)x, 32},
                            -60,
                            []()
                            {
                                DrawBox(0, 18, 3, 18, ink);
                                DrawBox(0, 40, 8, 8, gold);
                                DrawBox(0, 41, 4, 5, {2, 1.5f, .6f});
                                DrawBox(0, 50, 10, 2, ink);
                            });
    }
}

void CreateResidentHome(Actor &region, int i)
{
    const Color walls[] = {{.52f, .44f, .32f},
                           {.40f, .52f, .42f},
                           {.57f, .40f, .32f},
                           {.54f, .43f, .50f},
                           {.38f, .46f, .51f},
                           {.48f, .49f, .34f},
                           {.59f, .48f, .33f}};
    const Color wall = walls[i];
    Actor &house = AddCachedPixelActor(
        region,
        "resident-home-" + std::to_string(i),
        residentHomes[i].house,
        0,
        [wall]()
        {
            DrawBox(0, -5, 73, 8, ink);
            DrawBox(0, 40, 64, 44, ink);
            DrawBox(0, 40, 60, 40, wall);
            for (int roof = 0; roof < 5; ++roof)
            {
                DrawBox(0, 80 + roof * 7.f, 74 - roof * 10.f, 5, {.33f, .24f, .24f});
            }
            DrawBox(0, 19, 14, 23, ink);
            DrawBox(0, 18, 10, 20, {.25f, .20f, .17f});
            DrawBox(6, 17, 2, 2, gold);
            for (int side : {-1, 1})
            {
                DrawBox(side * 37.f, 43, 15, 17, ink);
                DrawBox(side * 37.f, 43, 11, 13, {.27f, .40f, .46f});
                DrawBox(side * 37.f, 43, 1, 13, paper);
                DrawBox(side * 37.f, 43, 11, 1, paper);
                DrawBox(side * 58.f, -9, 8, 7, {.36f, .26f, .20f});
                DrawBox(side * 58.f, 0, 10, 5, {.30f, .48f, .31f});
            }
            DrawBox(0, -18, 23, 4, {.47f, .43f, .36f});
        },
        {},
        RenderPass::World,
        true);
    house.blocksMovement = true;
    house.boundsMin = {-62, 0};
    house.boundsMax = {62, 90};
    AddPixelActor(
        house,
        "porch-light",
        {20, 29},
        1,
        []()
        {
            DrawBox(0, 0, 4, 6, gold);
        },
        [i](Actor &self, float)
        {
            self.visible = residentRoutines[i].atHome;
        });
    AddWorldText(
        house,
        "address",
        {-72, 132},
        [i]() -> const char *
        {
            static std::array<std::string, 7> labels;
            labels[i] = g_Life.ResidentName(i) + "의 집";
            return labels[i].c_str();
        },
        []()
        {
            return worldBuilding;
        });
}

void InitializeScene()
{
    g_PlayerActor.layer = 0;
    g_PlayerActor.sortByDepth = true;

    Actor &world = g_Scene.Add(std::unique_ptr<Actor>(new Actor("world")));
    for (int map = 0; map < 5; ++map)
    {
        Actor &region = world.AddChild(
            std::unique_ptr<Actor>(new FunctionalActor("district-" + std::to_string(map),
                                                       {},
                                                       [map](Actor &self, float)
                                                       {
                                                           self.visible = true;
                                                       })));
        region.Position() = game::RegionOrigin(map);
        CreateDistrictActors(region, map);

        const Color coats[] = {{.17f, .35f, .58f},
                               {.53f, .38f, .26f},
                               {.20f, .51f, .35f},
                               {.65f, .21f, .35f},
                               {.22f, .43f, .48f},
                               {.46f, .36f, .57f},
                               {.64f, .43f, .24f}};
        for (int i = 0; i < 7; ++i)
        {
            if (residents[i].map != map)
            {
                continue;
            }

            const Color coat = coats[i];
            CreateResidentHome(region, i);
            Actor &npc = AddPixelActor(
                region,
                residents[i].name,
                {residents[i].x, residents[i].y},
                0,
                [coat, i]()
                {
                    const Color appearance =
                        g_Life.residents[i].generation > 0
                            ? Color{coat.r * .7f + .12f, coat.g * .7f + .10f, coat.b * .7f + .08f}
                            : coat;
                    Person(0, 0, appearance, npcWalking[i]);
                    DrawBox(0, 80, 12, 12, ink);
                },
                [i](Actor &self, float dt)
                {
                    TickResident(i, self, dt);
                },
                RenderPass::World,
                true);
            AddWorldText(
                npc,
                "name",
                {-65, 48},
                [i]()
                {
                    return ResidentDisplayName(i);
                },
                []()
                {
                    return worldName;
                });
            AddWorldText(
                npc,
                "quest-status",
                {-6, 75},
                [i]()
                {
                    return progress[i].stage == 3 ? "완" : progress[i].stage == 2 ? "?" : "!";
                },
                [i]()
                {
                    return progress[i].stage == 3 ? worldBuilding : worldObjective;
                });
        }
    }

    for (int i = 0; i < 4; ++i)
    {
        Actor &warp = AddCachedPixelActor(world,
                                          "warp-" + std::to_string(i),
                                          {warpX[i], warpY[i]},
                                          -50,
                                          []()
                                          {
                                              DrawBox(0, 0, 23, 15, ink);
                                              DrawBox(0, 0, 19, 11, {.18f, .55f, .62f});
                                              DrawBox(0, 0, 7, 3, paper);
                                              DrawBox(6, 4, 3, 3, paper);
                                          });
        AddWorldText(
            warp,
            "destination",
            {-30, 28},
            [i]()
            {
                const int destinations[] = {1, 4, 3, 2};
                return districtNames[district == 0 ? destinations[i] : 0];
            },
            []()
            {
                return worldBuilding;
            });
    }

    for (int i = 0; i < 3; ++i)
    {
        AddPixelActor(
            world,
            "enemy-" + std::to_string(i),
            {enemyX[i], enemyY},
            0,
            [i]()
            {
                Person(0, 0, enemyFlash[i] > 0 ? paper : Color{.55f, .13f, .19f});
                DrawBox(0, 48, 25, 4, ink);
                const float hp = (std::min)(1.f, enemyHp[i] / (50 + district * 8));
                DrawBox(-23 + 23 * hp, 48, 23 * hp, 2, {.82f, .25f, .24f});
            },
            [i](Actor &self, float)
            {
                self.visible = false; // The life-story prototype has no combat encounters.
            },
            RenderPass::World,
            true);
    }

    for (int q = 0; q < 7; ++q)
    {
        Actor &object = AddPixelActor(
            world,
            "quest-object-" + std::to_string(q),
            {},
            10,
            [q]()
            {
                DrawBox(0, -3, 20, 4, ink);
                QuestIcon(0, 0, q);
            },
            [q, lastStep = static_cast<const QuestStep *>(nullptr)](Actor &self, float) mutable
            {
                const auto *step = CurrentStep(q);
                self.visible = step && step->npc < 0;
                if (step && step != lastStep)
                {
                    self.SetWorldPosition(game::WorldPoint(step->map, {step->x, step->y}));
                }
                lastStep = step;
            });
        AddWorldText(
            object,
            "objective",
            {-65, 40},
            [q]()
            {
                const auto *step = CurrentStep(q);
                return step ? step->goal : "";
            },
            []()
            {
                return worldObjective;
            });
    }

    AddPixelActor(
        world,
        "repaired-theater-lamp",
        {310, 110},
        10,
        []()
        {
            QuestIcon(0, 0, 3);
        },
        [](Actor &self, float)
        {
            self.visible =
                district == 1 && (progress[3].items >= 2 || (g_Life.communityProjects & (1 << 3)));
        });
    AddPixelActor(
        world,
        "repaired-alley-lamp",
        {310, 60},
        10,
        []()
        {
            QuestIcon(0, 0, 6);
        },
        [](Actor &self, float)
        {
            self.visible =
                district == 4 && (progress[6].items >= 7 || (g_Life.communityProjects & (1 << 6)));
        });

    AddPixelActor(
        g_PlayerActor,
        "weapon-slash",
        {22, 30},
        20,
        []()
        {
            for (int i = 0; i < 4; ++i)
            {
                DrawBox(i * 4.f, -i * 8.f, 3, 5, paper);
            }
        },
        [](Actor &self, float)
        {
            self.visible = attackWait > .2f;
        });

    AddPixelActor(world,
                  "life-farm",
                  kLifeFarm,
                  5,
                  DrawLifeFarm,
                  [](Actor &self, float)
                  {
                      self.visible = district == 0 && tutorialStage >= 8;
                  });
    AddWorldText(
        *world.Find("life-farm"),
        "farm-label",
        {-44, 40},
        []()
        {
            return "내 밭 · 씨앗을 심고 수확하기";
        },
        []()
        {
            return worldObjective;
        });
    AddPixelActor(world,
                  "life-home",
                  kLifeHome,
                  5,
                  DrawLifeHome,
                  [](Actor &self, float)
                  {
                      self.visible = district == 0 && tutorialStage >= 8;
                  });
    AddWorldText(
        *world.Find("life-home"),
        "home-label",
        {-44, 40},
        []()
        {
            return "체험집 벤치";
        },
        []()
        {
            return worldBuilding;
        });

    Actor &effects = g_Scene.Add(std::unique_ptr<Actor>(new Actor("effects")));
    AddPixelActor(effects,
                  "rain",
                  {},
                  30,
                  DrawRain,
                  [](Actor &self, float dt)
                  {
                      self.visible = rain;
                      g_RainOffset = std::fmod(g_RainOffset + dt * 220, 860.f);
                  });

    Actor &ui = g_Scene.Add(std::unique_ptr<Actor>(new FunctionalActor(
        "ui",
        {},
        [](Actor &self, float)
        {
            const bool showHud = (tutorialStage >= 8 || tutorialPage < 0) && !helpOpen &&
                                 !confirmExit && !confirmReset && !LifeModal();
            for (const auto &child : self.Children())
            {
                if (child->Name() != "tutorial" && child->Name() != "dialogue-and-journal")
                {
                    child->visible = showHud;
                }
            }
        })));
    AddPixelActor(ui, "vitals", {}, 10, DrawVitals, {}, RenderPass::Overlay);
    AddPixelActor(ui, "district-title", {}, 10, DrawDistrictHud, {}, RenderPass::Overlay);
    AddPixelActor(ui, "quest-tracker", {}, 10, DrawQuestTracker, {}, RenderPass::Overlay);
    AddPixelActor(ui, "notice", {}, 10, DrawNoticeHud, {}, RenderPass::Overlay);
    AddPixelActor(ui, "inventory", {}, 10, DrawInventoryHud, {}, RenderPass::Overlay);
    AddPixelActor(ui, "minimap", {}, 12, DrawMinimap, {}, RenderPass::Overlay);
    AddPixelActor(ui, "controls", {}, 10, DrawControlsHud, {}, RenderPass::Overlay);
    AddPixelActor(ui, "navigation", {}, 10, DrawNavigationHud, {}, RenderPass::Overlay);
    AddPixelActor(ui, "facility-labels", {}, 5, DrawFacilityLabels, {}, RenderPass::Overlay);
    AddPixelActor(ui, "interaction-hint", {}, 10, DrawInteractionHint, {}, RenderPass::Overlay);
    AddPixelActor(ui, "dialogue-and-journal", {}, 40, DrawModalHud, {}, RenderPass::Overlay);
    AddPixelActor(
        ui,
        "tutorial",
        {},
        30,
        DrawTutorial,
        [](Actor &self, float)
        {
            self.visible = !confirmReset && !confirmExit && !helpOpen && !LifeModal();
        },
        RenderPass::Overlay);

    g_SceneInitialized = true;
    ResetResidentRoutines();
    g_Scene.Update(0);
}

void BuildQuestIcon(float x, float y, int q)
{
    if (q == 0)
    {
        DrawBox(x, y + 12, 12, 12, gold);
        DrawBox(x, y + 12, 9, 9, paper);
        DrawBox(x, y + 16, 1, 4, ink);
        DrawBox(x + 3, y + 12, 3, 1, ink);
        DrawBox(x, y + 27, 4, 3, gold);
    }
    else if (q == 2)
    {
        DrawBox(x, y + 12, 14, 10, ink);
        DrawBox(x, y + 12, 10, 14, ink);
        DrawBox(x, y + 12, 7, 7, {.2f, .5f, .8f});
        DrawBox(x, y + 12, 2, 2, paper);
    }
    else if (q == 4)
    {
        DrawBox(x, y + 12, 15, 12, {.5f, .3f, .15f});
        DrawBox(x, y + 12, 2, 12, gold);
        DrawBox(x, y + 12, 15, 2, gold);
    }
    else if (q == 6 && progress[q].items == 1)
    {
        for (int i = 0; i < 4; ++i)
        {
            DrawBox(x - 10 + i * 6.f, y + 12, 3, 4, i % 2 ? gold : paper);
            DrawBox(x - 10 + i * 6.f, y + 20, 3, 4, i % 2 ? paper : gold);
        }
    }
    else if (q == 6 && progress[q].items == 2)
    {
        DrawBox(x, y + 8, 16, 4, gold);
        DrawBox(x, y + 15, 6, 5, ink);
    }
    else if (q == 3 || q == 6)
    {
        DrawBox(x, y + 14, 9, 12, gold);
        DrawBox(x, y + 14, 6, 9, paper);
        DrawBox(x, y, 12, 3, ink);
        DrawBox(x, y + 27, 12, 3, ink);
    }
    else
    {
        ItemIcon(x, y, 0);
    }
}

void QuestIcon(float x, float y, int q)
{
    const int phase =
        q == 6 && (progress[q].items == 1 || progress[q].items == 2) ? progress[q].items : 0;
    static const game::RectMesh *variants[7][3] = {};
    auto &mesh = variants[q][phase];
    if (!mesh)
    {
        mesh = &g_MeshCache.Get(g_GeometryRevision + "quest-icon/" + std::to_string(q) + "/" +
                                    std::to_string(phase),
                                [q]()
                                {
                                    return CaptureMesh(
                                        [q]()
                                        {
                                            BuildQuestIcon(0, 0, q);
                                        });
                                });
    }
    DrawMesh(*mesh, x, y);
}

bool DrawQuestOverlay()
{
    if (!QuestModal())
    {
        return false;
    }

    Panel(640, 342, 1000, 440);

    if (talkNpc >= 0)
    {
        UiText(180, 166, ResidentDisplayName(talkNpc), gold);
        UiText(180, 205, "이야기할 항목을 숫자 키로 선택하세요.", guideColor);
        char row[512];

        for (int i = 0; i < (int)talkOptions.size(); ++i)
        {
            int q = talkOptions[i];
            sprintf_s(row,
                      "[%d] %s · %s",
                      i + 1,
                      questTitles[q],
                      progress[q].stage == 0   ? "의뢰 수락"
                      : progress[q].stage == 2 ? "완료 보고"
                      : progress[q].stage == 3 ? "후일담"
                                               : GoalText(q));
            UiText(180, 260 + i * 45.f, row, paper, 900);
        }
    }
    else if (acceptedQuest >= 0)
    {
        int q = acceptedQuest;
        UiText(180, 167, "새 의뢰를 받았습니다", gold);
        UiText(180, 210, questTitles[q]);
        QuestIcon(g_PlayerX - 400, g_PlayerY + 40, q);
        UiParagraph(300, 285, 750, ItemText(q), guideColor, 2);
        UiParagraph(180, 365, 900, GoalText(q), guideColor, 2);
        UiText(180, 440, districtNames[quests[q][0].map], guideColor);
        UiParagraph(180,
                    500,
                    900,
                    "[스페이스] 시작하기 · 미발견 물건은 현장에서 직접 찾아야 합니다.",
                    guideColor,
                    2);
    }
    else if (readQuest >= 0)
    {
        const auto *s = &readSnapshot;
        UiText(180, 167, s->npc >= 0 ? ResidentDisplayName(s->npc) : "조사 결과", gold);
        UiParagraph(180, 224, 900, CurrentStoryText(s->goal).c_str(), guideColor, 2);
        UiParagraph(180,
                    300,
                    900,
                    CurrentStoryText(s->reply).c_str(),
                    s->npc >= 0 ? dialogueColor : guideColor,
                    3);
        UiParagraph(180, 420, 900, ItemText(readQuest), guideColor, 2);
        UiText(180, 495, "[스페이스] 계속 진행", guideColor);
    }
    else if (repairing)
    {
        UiText(180, 175, "전등 수리 작업대", gold);
        UiText(180, 240, "올바른 순서: 전선 연결 → 전구 끼우기 → 점등", guideColor);
        UiText(180, 310, "[1] 전구 끼우기    [2] 전선 연결    [3] 점등", paper);
        char row[64];
        sprintf_s(row, "수리 진행 %d / 3", repairOrder);
        UiText(180, 390, row, guideColor);
        UiText(180, 450, notice, muted);
    }

    UiText(180, 535, "[이스케이프] 닫기 · 완료한 행동은 저장됩니다.", guideColor);

    return true;
}

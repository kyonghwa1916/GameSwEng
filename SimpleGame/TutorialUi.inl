void DrawTutorial()
{
    if (tutorialStage >= 8)
    {
        return;
    }

    // Replace the optional-quest tracker while teaching the chapter-one controls.
    Panel(1060, 118, 408, 212);
    UiText(874, 38, "1장 · 너무 늦게 돌아온 사람", gold);
    UiText(874, 78, tutorialGoals[tutorialStage], paper);
    UiText(874, 115, tutorialStage == 7 ? "목적지: 월영거리" : "목적지: 시계광장", muted);
    UiText(874,
           153,
           WatchReturned()          ? "회중시계 · 반환 완료"
           : progress[0].items >= 2 ? "회중시계 · 소지"
           : tutorialStage >= 3     ? "회중시계 · 미발견"
                                    : "서우의 편지 · 소지",
           guideColor);
    UiText(874, 195, "이동: 방향키  /  대화: 스페이스", gold);

    if (tutorialPage < 0)
    {
        float x = TutorialX(), y = TutorialY();
        UiText((x - g_PlayerX) + 610, 340 - (y - g_PlayerY), "▼ 목표", gold);
        Panel(640, 535, 480, 42);
        UiText(423, 541, "대상 곁에서 [스페이스] 상호작용", gold);

        return;
    }

    const auto &scene = tutorialScenes[tutorialStage];

    if (tutorialPage >= (int)scene.size())
    {
        return;
    }

    const auto &line = scene[tutorialPage];
    UiBox(640, 44, 1280, 88, ink);
    UiBox(640, 682, 1280, 76, ink);
    Panel(640, 438, 1176, 348);
    UiText(82, 305, "마지막 불빛 · 1장", muted);
    UiText(82, 350, line.speaker, gold);
    Color body = line.tone == StoryTone::Guide       ? guideColor
                 : line.tone == StoryTone::Narration ? narrationColor
                                                     : dialogueColor;
    UiText(82, 406, line.first, body);
    UiText(82, 452, line.second, body);
    UiText(82,
           523,
           line.tone == StoryTone::Guide       ? "진행 안내"
           : line.tone == StoryTone::Memory    ? "회상"
           : line.tone == StoryTone::Narration ? "장면 설명"
                                               : "대화",
           line.tone == StoryTone::Guide ? guideColor : muted);
    char count[64];
    sprintf_s(count, "%d / %d", tutorialPage + 1, (int)scene.size());
    UiText(82, 572, count, muted);
    UiText(910, 572, "[스페이스] 다음 이야기", guideColor);
}

void DrawTutorial()
{
    if (tutorialStage >= 8 || journal)
    {
        return;
    }
    if (tutorialPage < 0)
    {
        Panel(1060, 132, 408, 240);
        UiText(874, 38, "1장  /  한 달의 이웃", gold);
        UiParagraph(874, 77, 366, tutorialGoals[tutorialStage], paper, 2);
        UiText(874, 141, tutorialStage == 7 ? "목적지  생활거리" : "목적지  마을마당", guideColor);
        UiText(874,
               175,
               WatchReturned()          ? "공동밭 일지 · 반환 완료"
               : progress[0].items >= 2 ? "공동밭 일지 · 소지"
               : tutorialStage >= 3     ? "공동밭 일지 · 미발견"
                                        : "체험살이 안내장 · 소지",
               paper);
        char step[64];
        sprintf_s(step, "이야기 %d / 8     [F1] 플레이 안내", tutorialStage + 1);
        UiText(874, 235, step, muted);
        for (int i = 0; i < 8; ++i)
        {
            UiBox(894 + i * 45.f, 207, 35, 4, i <= tutorialStage ? gold : Color{.16f, .23f, .28f});
        }
        return;
    }
    const auto &scene = tutorialScenes[tutorialStage];
    if (tutorialPage >= static_cast<int>(scene.size()))
    {
        return;
    }
    const auto &line = scene[tutorialPage];
    const Color body = line.tone == StoryTone::Guide       ? guideColor
                       : line.tone == StoryTone::Narration ? narrationColor
                                                           : dialogueColor;
    UiBox(640, 54, 1280, 108, {.95f, .94f, .85f});
    UiBox(640, 680, 1280, 80, {.95f, .94f, .85f});
    UiText(54, 49, "한 달의 이웃", gold);
    UiText(54, 81, "1장  ·  출근 대신 첫 인사를", muted);
    UiText(1030, 49, "F1  플레이 안내", muted, 200);
    Panel(640, 437, 1176, 350);
    UiText(82,
           305,
           line.tone == StoryTone::Guide       ? "다음 여정"
           : line.tone == StoryTone::Narration ? "마을의 하루"
                                               : "대화",
           muted);
    UiText(82, 350, line.speaker, gold, 1080);
    UiParagraph(82, 398, 1096, line.first, body, 2, 28);
    UiParagraph(82, 472, 1096, line.second, body, 2, 28);
    char count[64];
    sprintf_s(count, "%02d / %02d", tutorialPage + 1, static_cast<int>(scene.size()));
    UiText(82, 581, count, muted);
    UiText(730, 581, "Space  다음 장면   ·   Enter  이 대화 마치기", guideColor, 460);
    for (int i = 0; i < static_cast<int>(scene.size()); ++i)
    {
        UiBox(246 + i * 25.f, 576, 16, 3, i <= tutorialPage ? gold : Color{.18f, .25f, .29f});
    }
    UiText(54,
           686,
           "마을에 첫인사를 마치면 내 밭에 무를 심어 보세요. 첫 수확으로 이웃과 밥상을 차릴 수 있습니다.",
           muted);
    UiText(1048, 686, "ESC  종료 메뉴", muted, 180);
}

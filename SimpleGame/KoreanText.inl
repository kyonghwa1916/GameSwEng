// UTF-8 UI strings are converted to UTF-16 for Windows' Korean font rasterizer.
struct UiGlyph
{
    GLuint list;
    int width;
};

std::map<wchar_t, UiGlyph> uiGlyphs;
HFONT uiFont = nullptr;

void ReleaseUiFont()
{
    for (const auto &entry : uiGlyphs)
    {
        glDeleteLists(entry.second.list, 1);
    }

    uiGlyphs.clear();

    if (uiFont)
    {
        DeleteObject(uiFont);
        uiFont = nullptr;
    }
}

void DrawText(float x, float y, const char *text, Color color)
{
    if (!text || !*text)
    {
        return;
    }

    const int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, -1, nullptr, 0);

    if (count <= 1)
    {
        return;
    }

    std::wstring wide(count, L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, -1, &wide[0], count);

    if (!uiFont)
    {
        uiFont = CreateFontW(-16,
                             0,
                             0,
                             0,
                             FW_NORMAL,
                             FALSE,
                             FALSE,
                             FALSE,
                             HANGEUL_CHARSET,
                             OUT_DEFAULT_PRECIS,
                             CLIP_DEFAULT_PRECIS,
                             NONANTIALIASED_QUALITY,
                             DEFAULT_PITCH | FF_DONTCARE,
                             L"맑은 고딕");
    }

    HDC dc = wglGetCurrentDC();

    if (!dc || !uiFont)
    {
        return;
    }

    HGDIOBJ previous = SelectObject(dc, uiFont);
    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);

    if (viewport[2] <= 0 || viewport[3] <= 0)
    {
        SelectObject(dc, previous);

        return;
    }

    g_BatchRenderer.Flush(game::FlushReason::Text);
    glUseProgram(0);
    glColor3f(color.r, color.g, color.b);
    float cursor = x;
    glRasterPos2f(cursor, y);

    for (int i = 0; i < count - 1; ++i)
    {
        wchar_t ch = wide[i];

        if (ch == L'\n')
        {
            cursor = x;
            y -= 40.f / viewport[3];
            glRasterPos2f(cursor, y);
            continue;
        }

        auto found = uiGlyphs.find(ch);

        if (found == uiGlyphs.end())
        {
            GLuint list = glGenLists(1);
            SIZE size = {};
            GetTextExtentPoint32W(dc, &ch, 1, &size);

            if (!list || !wglUseFontBitmapsW(dc, ch, 1, list))
            {
                if (list)
                {
                    glDeleteLists(list, 1);
                }

                continue;
            }

            found = uiGlyphs.emplace(ch, UiGlyph{list, size.cx}).first;
        }

        const float advance = 2.f * found->second.width / viewport[2];

        if (cursor + advance > .97f && cursor > x)
        {
            cursor = x;
            y -= 40.f / viewport[3];
            glRasterPos2f(cursor, y);
        }

        glCallList(found->second.list);
        g_FrameProfiler.RecordTextCall();
        cursor += advance;
    }

    SelectObject(dc, previous);
}

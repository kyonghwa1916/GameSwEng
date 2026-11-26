// Text layout uses logical 1280x720 pixels, independently of window/DPI size.
struct UiGlyph
{
    GLuint list;
    int width;
};

std::map<wchar_t, UiGlyph> uiGlyphs;
std::map<wchar_t, int> uiWidths;
HFONT uiFont = nullptr;
int uiFontPixels = 0;

void ReleaseUiFont()
{
    for (const auto &entry : uiGlyphs)
    {
        glDeleteLists(entry.second.list, 1);
    }
    uiGlyphs.clear();
    uiWidths.clear();
    if (uiFont)
    {
        DeleteObject(uiFont);
        uiFont = nullptr;
    }
    uiFontPixels = 0;
}

// Shared by rendering and tests. Long Korean text wraps inside its own panel.
std::vector<std::wstring> LayoutUiText(const std::wstring &text,
                                       float maxWidth,
                                       int maxLines,
                                       const std::function<float(wchar_t)> &width)
{
    std::vector<std::wstring> lines;
    if (text.empty() || maxLines < 1)
    {
        return lines;
    }
    std::wstring line;
    float used = 0;
    bool truncated = false;
    for (std::size_t i = 0; i < text.size(); ++i)
    {
        const wchar_t ch = text[i];
        if (ch == L'\r')
        {
            continue;
        }
        const float advance = ch == L'\n' ? 0 : width(ch);
        if (ch == L'\n' || (maxWidth > 0 && !line.empty() && used + advance > maxWidth))
        {
            if (static_cast<int>(lines.size()) + 1 >= maxLines)
            {
                truncated = ch != L'\n' || i + 1 < text.size();
                break;
            }
            lines.push_back(line);
            line.clear();
            used = 0;
            if (ch == L'\n' || ch == L' ')
            {
                continue;
            }
        }
        line += ch;
        used += advance;
    }
    if (truncated)
    {
        const float ellipsis = width(L'…');
        while (!line.empty() && maxWidth > 0 && used + ellipsis > maxWidth)
        {
            used -= width(line.back());
            line.pop_back();
        }
        if (maxWidth <= 0 || ellipsis <= maxWidth)
        {
            line += L'…';
        }
    }
    lines.push_back(line);
    return lines;
}

void DrawText(float x,
              float y,
              const char *text,
              Color color,
              float maxWidth = 0,
              int maxLines = 1,
              float lineHeight = 26,
              bool worldLabel = false)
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
    wide.pop_back();

    HDC dc = wglGetCurrentDC();
    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    if (!dc || viewport[2] <= 0 || viewport[3] <= 0)
    {
        return;
    }
    const float scale = viewport[3] / 720.f;
    const int fontPixels = (std::max)(10, static_cast<int>(std::lround(16 * scale)));
    if (!uiFont || uiFontPixels != fontPixels)
    {
        ReleaseUiFont();
        uiFont = CreateFontW(-fontPixels,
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
        uiFontPixels = fontPixels;
    }
    if (!uiFont)
    {
        return;
    }
    HGDIOBJ previous = SelectObject(dc, uiFont);
    const auto width = [dc, scale](wchar_t ch)
    {
        auto found = uiWidths.find(ch);
        if (found == uiWidths.end())
        {
            SIZE size = {};
            GetTextExtentPoint32W(dc, &ch, 1, &size);
            found = uiWidths.emplace(ch, size.cx).first;
        }
        return found->second / scale;
    };
    const auto lines = LayoutUiText(wide, maxWidth, maxLines, width);
    if(worldLabel && !lines.empty()) {
        float textWidth=0;
        for(const auto &line:lines) {
            float lineWidth=0;for(wchar_t ch:line) lineWidth+=width(ch);
            textWidth=(std::max)(textWidth,lineWidth);
        }
        // Logical pixel coordinates keep the backing snug at every zoom and window size.
        const float centerX=x+textWidth/1280.f,centerY=y+5.f/360;
        g_BatchRenderer.Submit({centerX,centerY,(textWidth+14)/1280.f,13.f/360,.30f,.40f,.48f});
        g_BatchRenderer.Submit({centerX,centerY,(textWidth+12)/1280.f,12.f/360,.055f,.085f,.12f});
    }
    g_BatchRenderer.Flush(game::FlushReason::Text);
    glUseProgram(0);
    glColor3f(color.r, color.g, color.b);
    for (std::size_t row = 0; row < lines.size(); ++row)
    {
        // A valid anchor lets partially off-screen world labels remain visible.
        glRasterPos2f(0, 0);
        glBitmap(0,
                 0,
                 0,
                 0,
                 x * viewport[2] / 2,
                 (y - row * lineHeight / 360.f) * viewport[3] / 2,
                 nullptr);
        for (wchar_t ch : lines[row])
        {
            auto found = uiGlyphs.find(ch);
            if (found == uiGlyphs.end())
            {
                const GLuint list = glGenLists(1);
                if (!list || !wglUseFontBitmapsW(dc, ch, 1, list))
                {
                    if (list)
                    {
                        glDeleteLists(list, 1);
                    }
                    continue;
                }
                found =
                    uiGlyphs.emplace(ch, UiGlyph{list, static_cast<int>(width(ch) * scale)}).first;
            }
            glCallList(found->second.list);
            g_FrameProfiler.RecordTextCall();
        }
    }
    SelectObject(dc, previous);
}

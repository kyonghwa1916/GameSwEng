#include "stdafx.h"

#include <cmath>
#include <iostream>
#include <cstdio>
#include <fstream>
#include <string>
#include <algorithm>
#include <map>
#include <vector>
#include <utility>
#include <iterator>
#include <windows.h>

#include "SceneGraph.h"
#include "FunctionalActor.h"
#include "GameApplication.h"
#include "FrameProfiler.h"
#include "BatchRenderer.h"
#include "MeshCache.h"
#include "RuntimePaths.h"
#include "WorldMonitor.h"
#include "LifeSimulation.h"
#include "HomeEconomy.h"
#include "GameAudio.h"
#include "StylizedRenderer.h"
#include <sstream>
#include <iomanip>
#include <locale>
#include <cstdlib>
#include <cwchar>

#include "Dependencies\\glew.h"
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

namespace
{
GLFWwindow *g_Window = nullptr;
int g_FramebufferWidth = 1280;
int g_FramebufferHeight = 720;
double g_PreviousFrameTime = 0, g_LifeFrameSeconds = -1;

const int kWindowWidth = 1280;
const int kWindowHeight = 720;
const float kWorldHalfWidth = 1100.0f;
const float kWorldHalfHeight = 760.0f;

struct Color
{
    float r;
    float g;
    float b;
};

GLuint g_PostProcessProgram = 0;
GLuint g_SquareVbo = 0;
GLuint g_SceneFramebuffer = 0;
GLuint g_SceneTexture = 0;
game::FrameProfiler g_FrameProfiler;
game::WorldMonitor g_WorldMonitor;
game::LifeSimulation g_Life;
game::GameAudio g_Audio;
void RefreshMonitoring(bool force = false);
void ResetMonitorObservations();
void BeginRemoteInput();
void EndRemoteInput();
void PublishLifeEvents();
std::string MonitorNpcId(int index);
std::string MonitorMonsterId(int index);
game::BatchRenderer g_BatchRenderer;
game::StylizedRenderer g_StylizedRenderer;
game::MeshCache g_MeshCache;
game::RectMesh *g_CapturedMesh = nullptr;
const std::string g_GeometryRevision = "geometry-v1/" __DATE__ "/" __TIME__ "/";
game::SceneGraph g_Scene;
bool g_SceneInitialized = false;
game::Vector2 g_DrawOrigin;
void DrawPlayerActor(const game::Actor &actor);
void TickWorld(float deltaTime);

game::Actor &g_GameplayActor = g_Scene.Add(
    std::unique_ptr<game::Actor>(new game::FunctionalActor("gameplay",
                                                           {},
                                                           [](game::Actor &, float deltaTime)
                                                           {
                                                               if (deltaTime > 0)
                                                               {
                                                                   TickWorld(deltaTime);
                                                               }
                                                           })));

game::Actor &g_PlayerActor =
    g_Scene.Add(std::unique_ptr<game::Actor>(new game::FunctionalActor("player", DrawPlayerActor)));

// Compatibility aliases: save files, movement and camera share the actor's position.
float &g_PlayerX = g_PlayerActor.Position().x;
float &g_PlayerY = g_PlayerActor.Position().y;
float g_RainOffset = 0.0f;
const char *kPostProcessVertexShader = R"(
#version 330
in vec2 a_Position;
out vec2 v_Uv;
void main()
{
    v_Uv = a_Position * 0.5 + 0.5;
    gl_Position = vec4(a_Position, 0.0, 1.0);
}
)";

const char *kPostProcessFragmentShader = R"(
#version 330
in vec2 v_Uv;
layout(location = 0) out vec4 FragColor;
uniform sampler2D u_Scene;
uniform vec2 u_InvResolution;
uniform float u_Exposure;
uniform float u_Effects;
uniform float u_Shade;

void main()
{
    // Continuous matte illustration color; no pixel grid, color quantization,
    // depth of field, bloom, chromatic aberration or lens effects.
    vec3 color = max(vec3(0),texture(u_Scene,v_Uv).rgb);
    color = pow(color,vec3(1.0/2.2));
    color = mix(color,color*vec3(1.018,1.005,.98),u_Effects*.35);
    float luminance = dot(color, vec3(0.2126, 0.7152, 0.0722));
    FragColor = vec4(color * u_Shade, 1.0);
}
)";

GLuint CompileShader(GLenum type, const char *source)
{
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);

    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled == GL_FALSE)
    {
        char log[1024] = {};
        glGetShaderInfoLog(shader, sizeof(log), NULL, log);
        std::cerr << "셰이더 컴파일 실패: " << log << std::endl;
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

bool InitializeRenderer()
{
    GLint linked = GL_FALSE;
    const float square[] = {
        -1.0f, -1.0f, -1.0f, 1.0f, 1.0f, 1.0f, -1.0f, -1.0f, 1.0f, 1.0f, 1.0f, -1.0f};
    glGenBuffers(1, &g_SquareVbo);
    glBindBuffer(GL_ARRAY_BUFFER, g_SquareVbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(square), square, GL_STATIC_DRAW);

    if (!g_BatchRenderer.Initialize(g_SquareVbo,
                                    [](const std::string &message)
                                    {
                                        g_FrameProfiler.Event(message);
                                    }))
    {
        return false;
    }

    GLuint postVertexShader = CompileShader(GL_VERTEX_SHADER, kPostProcessVertexShader);
    GLuint postFragmentShader = CompileShader(GL_FRAGMENT_SHADER, kPostProcessFragmentShader);
    if (postVertexShader == 0 || postFragmentShader == 0)
    {
        if (postVertexShader != 0)
        {
            glDeleteShader(postVertexShader);
        }
        if (postFragmentShader != 0)
        {
            glDeleteShader(postFragmentShader);
        }
        return false;
    }
    g_PostProcessProgram = glCreateProgram();
    glAttachShader(g_PostProcessProgram, postVertexShader);
    glAttachShader(g_PostProcessProgram, postFragmentShader);
    glLinkProgram(g_PostProcessProgram);
    glDeleteShader(postVertexShader);
    glDeleteShader(postFragmentShader);
    glGetProgramiv(g_PostProcessProgram, GL_LINK_STATUS, &linked);
    if (linked == GL_FALSE)
    {
        std::cerr << "후처리 셰이더 연결에 실패했습니다." << std::endl;
        return false;
    }

    glGenFramebuffers(1, &g_SceneFramebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, g_SceneFramebuffer);
    glGenTextures(1, &g_SceneTexture);
    glBindTexture(GL_TEXTURE_2D, g_SceneTexture);
    glTexImage2D(
        GL_TEXTURE_2D, 0, GL_RGBA16F, kWindowWidth, kWindowHeight, 0, GL_RGBA, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, g_SceneTexture, 0);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        std::cerr << "장면 렌더링 버퍼를 초기화하지 못했습니다." << std::endl;
        return false;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return true;
}

// Route glDrawArrays submissions through this wrapper so all passes are counted.
void DrawArrays(GLenum mode, GLint first, GLsizei count)
{
    g_FrameProfiler.RecordDrawCall();
    glDrawArrays(mode, first, count);
}

void DrawBox(float worldX, float worldY, float halfWidth, float halfHeight, Color color)
{
    if (g_CapturedMesh)
    {
        g_CapturedMesh->push_back(
            {worldX, worldY, halfWidth, halfHeight, color.r, color.g, color.b});
        return;
    }

    g_BatchRenderer.Submit({(worldX + g_DrawOrigin.x - g_PlayerX) * 2.0f / kWindowWidth,
                            (worldY + g_DrawOrigin.y - g_PlayerY) * 2.0f / kWindowHeight,
                            halfWidth * 2.0f / kWindowWidth,
                            halfHeight * 2.0f / kWindowHeight,
                            color.r,
                            color.g,
                            color.b});
}

void DrawMesh(const game::RectMesh &mesh, float x = 0, float y = 0)
{
    if (!g_CapturedMesh)
    {
        g_MeshCache.RecordReuse();
        g_BatchRenderer.RecordMeshInstance();
    }
    for (const auto &rect : mesh)
    {
        DrawBox(x + rect.x, y + rect.y, rect.halfWidth, rect.halfHeight, {rect.r, rect.g, rect.b});
    }
}

game::RectMesh CaptureMesh(const std::function<void()> &draw)
{
    game::RectMesh mesh;

    struct CaptureScope
    {
        game::RectMesh *previous;

        CaptureScope(game::RectMesh &target) : previous(g_CapturedMesh)
        {
            g_CapturedMesh = &target;
        }

        ~CaptureScope()
        {
            g_CapturedMesh = previous;
        }
    } scope(mesh);

    draw();
    return mesh;
}

#include "KoreanText.inl"

void DrawRain();
#include "CityWorld.inl"

void DrawRain()
{
    for (int i = 0; i < 70; ++i)
    {
        const float x = g_PlayerX - 700.0f + static_cast<float>((i * 97) % 1400);
        float y = g_PlayerY - 430.0f + static_cast<float>((i * 53) % 860) - g_RainOffset;
        while (y < g_PlayerY - 430.0f)
        {
            y += 860.0f;
        }
        DrawBox(x, y, 1.0f, 10.0f, {0.33f, 0.52f, 0.66f});
    }
}

#include "PrototypeScene.inl"
#include "WorldMonitoring.inl"
#include "StylizedVillage.inl"

void ApplyPostProcess()
{
    glUseProgram(g_PostProcessProgram);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, g_SceneTexture);
    glUniform1i(glGetUniformLocation(g_PostProcessProgram, "u_Scene"), 0);
    glUniform2f(glGetUniformLocation(g_PostProcessProgram, "u_InvResolution"),
                1.0f / kWindowWidth,
                1.0f / kWindowHeight);
    glUniform1f(glGetUniformLocation(g_PostProcessProgram, "u_Exposure"), 1.0f);
    glUniform1f(glGetUniformLocation(g_PostProcessProgram, "u_Effects"), postFx ? 1.0f : 0.0f);
    const bool reading = tutorialStage < 8 && tutorialPage >= 0;
    const bool modal = QuestModal() || journal || pendingChoice >= 0 ||
                       helpOpen || confirmReset || confirmExit || LifeModal();
    glUniform1f(glGetUniformLocation(g_PostProcessProgram, "u_Shade"),
                (reading ? .82f : modal ? .74f : 1.f) * (1-doorFade*.9f));

    GLint position = glGetAttribLocation(g_PostProcessProgram, "a_Position");
    glEnableVertexAttribArray(position);
    glBindBuffer(GL_ARRAY_BUFFER, g_SquareVbo);
    glVertexAttribPointer(position, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 2, 0);
    DrawArrays(GL_TRIANGLES, 0, 6);
    glDisableVertexAttribArray(position);
}

void RenderScene()
{
    g_FrameProfiler.BeginFrame();
    g_BatchRenderer.BeginFrame();
    game::FrameContext context;
    context.district = district;
    context.tutorial = tutorialStage;
    context.rain = rain;
    context.postFx = postFx;
    context.width = g_FramebufferWidth;
    context.height = g_FramebufferHeight;
    using Clock = std::chrono::steady_clock;
    auto phaseStart = Clock::now();

    // Input/load can change state between idle callbacks and this render.
    g_Scene.Update(0);

    glBindFramebuffer(GL_FRAMEBUFFER, g_SceneFramebuffer);
    glClearColor(0.025f, 0.035f, 0.08f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glViewport(0, 0, kWindowWidth, kWindowHeight);
    g_BatchRenderer.BeginPass(false);
    DrawStylizedVillage();
    g_BatchRenderer.Flush(game::FlushReason::PassEnd);
    context.worldMs = std::chrono::duration<double, std::milli>(Clock::now() - phaseStart).count();
    phaseStart = Clock::now();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, g_FramebufferWidth, g_FramebufferHeight);
    glClear(GL_COLOR_BUFFER_BIT);
    const int viewWidth = (std::min)(g_FramebufferWidth, g_FramebufferHeight * 16 / 9);
    const int viewHeight = viewWidth * 9 / 16;
    const int viewX = (g_FramebufferWidth - viewWidth) / 2;
    const int viewY = (g_FramebufferHeight - viewHeight) / 2;
    glViewport(viewX, viewY, viewWidth, viewHeight);
    // Linear 3D lighting always needs display conversion. The existing postFx key
    // controls the optional warm grade, never the correctness of the output gamma.
    ApplyPostProcess();
    context.postMs = std::chrono::duration<double, std::milli>(Clock::now() - phaseStart).count();
    phaseStart = Clock::now();
    g_BatchRenderer.BeginPass(true);
    g_Scene.Render(game::RenderPass::Overlay);
    g_BatchRenderer.Flush(game::FlushReason::PassEnd);
    context.overlayMs =
        std::chrono::duration<double, std::milli>(Clock::now() - phaseStart).count();
    phaseStart = Clock::now();
    glfwSwapBuffers(g_Window);
    context.swapMs = std::chrono::duration<double, std::milli>(Clock::now() - phaseStart).count();
    g_FrameProfiler.EndFrame(g_BatchRenderer.Stats(), g_MeshCache.Stats(), context);
}

double LifeElapsedForFrame(double elapsed)
{
    // A slow active frame must still tick. Bound suspend gaps without offline catch-up.
    return std::isfinite(elapsed) && elapsed>0 ? (std::min)(2.0,elapsed) : 0;
}

void Idle()
{
    double now = glfwGetTime();
    const double elapsed = g_PreviousFrameTime > 0 ? (std::max)(0.0, now - g_PreviousFrameTime) : 0;
    float dt = static_cast<float>((std::min)(0.05, elapsed));
    g_PreviousFrameTime = now;
    // A long frame affects movement stability differently from an online life clock.
    // Minimized windows reset the baseline in the main loop.
    g_LifeFrameSeconds = LifeElapsedForFrame(elapsed);
    g_Scene.Update(0);
    BeginRemoteInput();
    g_Scene.Update(dt);
    EndRemoteInput();
    g_LifeFrameSeconds = -1;
    RefreshMonitoring();
}

std::wstring preferencesDirectory;
void ReadPreferences()
{
    std::ifstream input((preferencesDirectory + L"/one_month_options.txt").c_str());
    std::string tag;
    int mute, effects, prompts;
    if (input >> tag >> mute >> effects >> prompts && tag == "OPTIONS1" &&
        (mute==0 || mute==1) && (effects==0 || effects==1) && (prompts==0 || prompts==1)) {
        if (g_Audio.IsMuted() != (mute!=0)) g_Audio.ToggleMute();
        postFx = effects!=0;
        keepPrompts = prompts!=0;
    }
}

void SavePreferences()
{
    if (preferencesDirectory.empty()) return;
    const auto file = preferencesDirectory + L"/one_month_options.txt";
    const auto temp = file + L".tmp";
    std::ofstream out(temp.c_str());
    out << "OPTIONS1 " << g_Audio.IsMuted() << ' ' << postFx << ' ' << keepPrompts << '\n';
    out.close();
    if (!out || !MoveFileExW(temp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        sprintf_s(notice,"설정은 이번 실행에 적용했습니다. 설정 파일에 저장할 수 없습니다.");
}

void KeyInput(unsigned char key, int, int)
{
    g_Scene.Update(0);

    if(key=='m' || key=='M') {
        ShowLifeMessage(g_Audio.ToggleMute()?"소리를 껐습니다. [M] 다시 켜기":"BGM과 효과음을 켰습니다. [M] 음소거",false);
        SavePreferences();
        return;
    }
    if (titleSettings || helpOpen) {
        if(key=='p' || key=='P') {postFx=!postFx;SavePreferences();return;}
        if(key=='i' || key=='I') {keepPrompts=!keepPrompts;SavePreferences();return;}
        if(titleSettings) {
            if(key==27 || key==' ') titleSettings=false;
            return;
        }
    }
    if(titleOpen) {
        if(titleConfirmNew) {
            if(key=='1') {if(ResetWorld()) {titleOpen=false;titleConfirmNew=false;}}
            else if(key=='2' || key==27) titleConfirmNew=false;
            return;
        }
        if(key=='\r' || key==' ') key=static_cast<unsigned char>('1'+titleSelection);
        if(key=='1' && !titleHasSave) return;
        if(key>='1' && key<='4') titleSelection=key-'1';
        if(key=='1' && titleHasSave) titleOpen=false;
        else if(key=='2') {
            if(GetFileAttributesW(SavePath().c_str())!=INVALID_FILE_ATTRIBUTES) titleConfirmNew=true;
            else if(ResetWorld()) titleOpen=false;
        }
        else if(key=='3') {titleOpen=false;demoFromTitle=true;demoMenuOpen=true;}
        else if(key=='4' || key==27) {if(g_Window) glfwSetWindowShouldClose(g_Window,GLFW_TRUE);}
        std::fill(std::begin(keys),std::end(keys),false);
        return;
    }
    if(HandlePresentationInput(key)) return;

    if (key >= 'A' && key <= 'Z')
    {
        key += 'a' - 'A';
    }
    if (confirmExit)
    {
        if (key == '1' && SaveWorld(true))
        {
            glfwSetWindowShouldClose(g_Window, GLFW_TRUE);
        }
        else if (key == '2' || key == 27)
        {
            confirmExit = false;
        }
        return;
    }
    if (helpOpen)
    {
        if (key == 27 || key == ' ')
        {
            helpOpen = false;
        }
        return;
    }
    if (confirmReset)
    {
        if (key == '1')
        {
            ResetWorld();
        }
        else if (key == '2' || key == 27)
        {
            confirmReset = false;
        }
        return;
    }
    if (HandleLifeInput(key))
    {
        return;
    }
    if(key=='\t' && !LifeModal() && !QuestModal()) {
        journal=!journal; std::fill(std::begin(keys),std::end(keys),false); return;
    }
    if(journal && key==27) { journal=false; return; }
    if(journal && tutorialStage<8) return;
    if (tutorialStage < 8)
    {
        if(tutorialPage>=0 && key=='\r') {
            tutorialPage=TutorialPageCount(tutorialStage)-1;
            TutorialInteract();
            return;
        }
        if(tutorialPage<0 && !journal && (key=='e' || key==' ')) {
            if(TryLifeInteract()) return;
        }
        if (key == ' ')
        {
            TutorialInteract();
            return;
        }
        if (key == 27)
        {
            confirmExit = true;
            std::fill(std::begin(keys), std::end(keys), false);
            return;
        }
        if (tutorialPage < 0)
        {
            keys[key] = true;
        }
        return;
    }
    if (QuestModal())
    {
        if (key == 27)
        {
            ClearQuestModal();
            return;
        }
        if (key == ' ')
        {
            QuestInteract();
        }
        if (key >= '1' && key <= '7')
        {
            QuestChoice(key - '0');
        }
        return;
    }
    keys[key] = true;
    if (key == 27)
    {
        if (journal)
        {
            journal = false;
        }
        else if (pendingChoice >= 0)
        {
            pendingChoice = -1;
        }
        else
        {
            confirmExit = true;
            std::fill(std::begin(keys), std::end(keys), false);
        }
        return;
    }
    if (key == '\t')
    {
        journal = !journal;
        return;
    }
    if (journal)
    {
        if (key >= '1' && key <= '7')
        {
            tracked = key - '1';
        }
        return;
    }
    if (key == ' ')
    {
        if (pendingChoice < 0 && TryLifeInteract())
        {
            return;
        }
        QuestInteract();
        return;
    }
    if (key == '1' || key == '2')
    {
        QuestChoice(key - '0');
    }
    if (pendingChoice >= 0)
    {
        return;
    }
    if (key == 'r')
    {
        rain = !rain;
    }
    if (key == 'p')
    {
        postFx = !postFx;
        SavePreferences();
    }
}

void SpecialKeyInput(int key, int, int)
{
    if(titleOpen) {
        if(key==GLFW_KEY_F1 && !titleConfirmNew) {titleSettings=!titleSettings;return;}
        if(titleSettings) return;
        if(key==GLFW_KEY_F2 && !titleConfirmNew) KeyInput('3',0,0);
        else if(!titleConfirmNew && (key==GLFW_KEY_UP || key==GLFW_KEY_DOWN)) {
            titleSelection=(titleSelection+(key==GLFW_KEY_UP?3:1))%4;
            if(!titleHasSave && titleSelection==0) titleSelection=key==GLFW_KEY_UP?3:1;
        }
        return;
    }
    if(key==GLFW_KEY_F2) {
        if(confirmExit || confirmReset) return;
        demoMenuOpen=!demoMenuOpen;helpOpen=false;
        if(!demoMenuOpen && demoFromTitle && !demoActive) {titleOpen=true;demoFromTitle=false;}
        std::fill(std::begin(keys),std::end(keys),false);return;
    }
    if(demoMenuOpen) return;
    if (key == GLFW_KEY_F1)
    {
        helpOpen = !helpOpen;
        std::fill(std::begin(keys), std::end(keys), false);
        return;
    }
    if (confirmExit || helpOpen)
    {
        return;
    }
    if (key == GLFW_KEY_F6)
    {
        if (!LifeModal() && !QuestModal())
        {
            lifeTimeScale = lifeTimeScale == 1 ? 10 : lifeTimeScale == 10 ? 30 : 1;
            sprintf_s(notice, "생활 시간 %d배속 · 기본 하루는 접속 중 120초입니다.", lifeTimeScale);
        }
        return;
    }
    if (key == GLFW_KEY_F8)
    {
        confirmReset = true;
        for (bool &held : keys)
        {
            held = false;
        }
        return;
    }
    if (confirmReset)
    {
        return;
    }
    if (key == GLFW_KEY_F5)
    {
        SaveWorld(true);
        return;
    }
    if (key == GLFW_KEY_F9)
    {
        LoadWorld();
        return;
    }
    if (key == GLFW_KEY_UP)
    {
        keys['w'] = true;
    }
    if (key == GLFW_KEY_DOWN)
    {
        keys['s'] = true;
    }
    if (key == GLFW_KEY_LEFT)
    {
        keys['a'] = true;
    }
    if (key == GLFW_KEY_RIGHT)
    {
        keys['d'] = true;
    }
}

game::MonitorCommand g_RemoteCommand;
bool g_RemoteActive = false, g_RemoteInputApplied = false;
bool g_LocalKeys[256] = {};
std::chrono::steady_clock::time_point g_RemoteEnd;

void BeginRemoteInput()
{
    using Clock = std::chrono::steady_clock;
    if (g_RemoteActive && Clock::now() >= g_RemoteCommand.expiresAt)
    {
        g_WorldMonitor.FinishCommand(g_RemoteCommand.id, false, "Command expired");
        g_RemoteActive = false;
    }
    if (g_RemoteActive && Clock::now() >= g_RemoteEnd)
    {
        RefreshMonitoring(true);
        g_WorldMonitor.FinishCommand(
            g_RemoteCommand.id, true, "Input dispatched; inspect state for gameplay outcome");
        g_RemoteActive = false;
    }
    if (!g_RemoteActive)
    {
        if (!g_WorldMonitor.TakeCommand(g_RemoteCommand))
        {
            return;
        }
        g_RemoteActive = true;
        g_RemoteEnd = Clock::now() + std::chrono::milliseconds(g_RemoteCommand.durationMs);
    }
    const auto &action = g_RemoteCommand.name;
    if (g_RemoteCommand.kind=="action" && (action=="start_supper_demo" || action=="leave_demo" || action=="demo_next_day")) {
        bool ok=false;
        if(action=="start_supper_demo" && titleOpen && !titleConfirmNew && !titleSettings) {
            KeyInput('3',0,0);
            ok=StartPresentation(3);
        } else if(action=="leave_demo" && demoFromTitle && (demoActive || demoMenuOpen)) {
            ok=RestoreNormalPlay();
        } else if(action=="demo_next_day" && demoActive && !ClockPauseReason()) {
            const int oldDay=g_Life.day;
            PresentationNextDay();
            ok=g_Life.day>oldDay || g_Life.callPending;
        }
        RefreshMonitoring(true);
        g_WorldMonitor.FinishCommand(g_RemoteCommand.id,ok,ok?"Presentation updated":"Unavailable on this screen");
        g_RemoteActive=false;
        return;
    }
    if (confirmReset || confirmExit || helpOpen || demoMenuOpen || titleOpen)
    {
        g_WorldMonitor.FinishCommand(
            g_RemoteCommand.id,
            false,
            "Close the local confirmation/help panel before remote control");
        g_RemoteActive = false;
        return;
    }
    // Preserve physical keyboard state; remote held keys exist for this update only.
    std::copy(std::begin(keys), std::end(keys), std::begin(g_LocalKeys));
    g_RemoteInputApplied = true;
    const auto &name = g_RemoteCommand.name;
    if (g_RemoteCommand.kind == "move")
    {
        keys['w'] = keys['s'] = keys['a'] = keys['d'] = false;
        keys[name == "up" ? 'w' : name == "down" ? 's' : name == "left" ? 'a' : 'd'] = true;
    }
    else if (name == "share_harvest")
    {
        const bool changed=ShareFocusedHarvest();
        RefreshMonitoring(true);
        g_WorldMonitor.FinishCommand(g_RemoteCommand.id,changed,changed?"Harvest donated":"No available harvest at player");
        g_RemoteActive=g_RemoteInputApplied=false;
    }
    else if (name == "faster_time")
    {
        SpecialKeyInput(GLFW_KEY_F6, 0, 0);
    }
    else if (name == "cancel")
    {
        // Escape can save and exit the game. Cancel only closes in-game panels.
        ClearQuestModal();
        journal = lifeJournalOpen = nextCharacterPrompt = false;
        shopOpen=-1;
        socialNpc = -1;
        greetingResident = -1;
        pendingChoice = -1;
    }
    else
    {
        unsigned char key = 0;
        if (name == "relationships")
        {
            key = 'b';
        }
        else if (name == "farm")
        {
            key = 'e';
        }
        else if (name == "rest")
        {
            key = 'h';
        }
        else if (name == "call")
        {
            key = 't';
        }
        else if (name == "next_character")
        {
            key = 'n';
        }
        else if (name == "interact")
        {
            key = ' ';
        }
        else if (name == "journal")
        {
            key = '\t';
        }
        else if (name == "rain")
        {
            key = 'r';
        }
        else if (name == "postfx")
        {
            key = 'p';
        }
        else if (name.compare(0, 7, "choice_") == 0)
        {
            key = name.back();
        }
        if (key)
        {
            KeyInput(key, 0, 0);
        }
    }
}

void EndRemoteInput()
{
    if (!g_RemoteInputApplied)
    {
        return;
    }
    std::copy(std::begin(g_LocalKeys), std::end(g_LocalKeys), std::begin(keys));
    g_RemoteInputApplied = false;
    if (g_RemoteCommand.kind == "action" || std::chrono::steady_clock::now() >= g_RemoteEnd)
    {
        RefreshMonitoring(true);
        g_WorldMonitor.FinishCommand(
            g_RemoteCommand.id, true, "Input dispatched; inspect state for gameplay outcome");
        g_RemoteActive = false;
    }
}

void ReleaseRenderer()
{
    ReleaseUiFont();
    g_StylizedRenderer.Shutdown();
    g_BatchRenderer.Shutdown();
    if (g_SquareVbo != 0)
    {
        glDeleteBuffers(1, &g_SquareVbo);
        g_SquareVbo = 0;
    }
    if (g_PostProcessProgram != 0)
    {
        glDeleteProgram(g_PostProcessProgram);
        g_PostProcessProgram = 0;
    }
    if (g_SceneTexture != 0)
    {
        glDeleteTextures(1, &g_SceneTexture);
        g_SceneTexture = 0;
    }
    if (g_SceneFramebuffer != 0)
    {
        glDeleteFramebuffers(1, &g_SceneFramebuffer);
        g_SceneFramebuffer = 0;
    }
}

} // namespace

int RunGame(int argc, char **argv)
{
    SetConsoleOutputCP(CP_UTF8);
    const std::wstring baseDirectory = game::ExecutableDirectory();
    g_SaveDirectory = baseDirectory;
    preferencesDirectory = baseDirectory;
    ReadPreferences();
    g_FrameProfiler.Initialize(baseDirectory);
    g_MeshCache.Initialize(baseDirectory + L"/mesh_cache",
                           [](const std::string &message)
                           {
                               g_FrameProfiler.Event(message);
                           });
    std::printf(
        "[성능] 드로우콜은 배치와 후처리 호출 수입니다. 글자 호출은 CSV에 별도 기록합니다.\n");

    glewExperimental = GL_TRUE;
    (void)argc;
    (void)argv;
    glfwSetErrorCallback(
        [](int code, const char *description)
        {
            std::cerr << "[GLFW] " << code << ": " << description << std::endl;
        });
    if (!glfwInit())
    {
        MessageBoxW(nullptr,
                    L"그래픽 환경을 시작할 수 없습니다. 그래픽 드라이버와 OpenGL 3.3 지원 여부를 "
                    L"확인해 주세요.",
                    L"한 달의 이웃 · 실행 안내",
                    MB_OK | MB_ICONERROR);
        g_FrameProfiler.Shutdown();
        return 1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    // Korean glyphs use compatibility display lists.
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_COMPAT_PROFILE);
    glfwWindowHint(GLFW_SCALE_TO_MONITOR, GLFW_TRUE);
    g_Window = glfwCreateWindow(
        kWindowWidth, kWindowHeight, "한 달의 이웃 — 은퇴 후 한 달 살기", nullptr, nullptr);
    if (!g_Window)
    {
        MessageBoxW(
            nullptr,
            L"게임 창을 만들 수 없습니다. OpenGL 3.3을 지원하는 그래픽 드라이버가 필요합니다.",
            L"한 달의 이웃 · 실행 안내",
            MB_OK | MB_ICONERROR);
        glfwTerminate();
        g_FrameProfiler.Shutdown();
        return 1;
    }
    glfwMakeContextCurrent(g_Window);
    glfwSwapInterval(1);
    glfwSetWindowSizeLimits(g_Window, 960, 540, GLFW_DONT_CARE, GLFW_DONT_CARE);
    if (GLFWmonitor *monitor = glfwGetPrimaryMonitor())
    {
        int workX, workY, workWidth, workHeight, windowWidth, windowHeight;
        glfwGetMonitorWorkarea(monitor, &workX, &workY, &workWidth, &workHeight);
        glfwGetWindowSize(g_Window, &windowWidth, &windowHeight);
        windowWidth = (std::min)(windowWidth, (std::max)(960, workWidth - 64));
        windowHeight = (std::min)(windowHeight, (std::max)(540, workHeight - 96));
        glfwSetWindowSize(g_Window, windowWidth, windowHeight);
        glfwSetWindowPos(g_Window,
                         workX + (workWidth - windowWidth) / 2,
                         workY + (workHeight - windowHeight) / 2);
    }
    glfwGetFramebufferSize(g_Window, &g_FramebufferWidth, &g_FramebufferHeight);
    glfwSetFramebufferSizeCallback(g_Window,
                                   [](GLFWwindow *, int width, int height)
                                   {
                                       g_FramebufferWidth = width;
                                       g_FramebufferHeight = height;
                                   });
    glfwSetWindowFocusCallback(g_Window,
                               [](GLFWwindow *, int focused)
                               {
                                   if (!focused)
                                   {
                                       for (bool &held : keys)
                                       {
                                           held = false;
                                       }
                                   }
                               });
    glfwSetScrollCallback(g_Window,
                          [](GLFWwindow *, double, double vertical)
                          {
                              g_StylizedRenderer.ScrollZoom(vertical);
                          });
    glfwSetWindowCloseCallback(g_Window,
                               [](GLFWwindow *window)
                               {
                                   if (!titleOpen && !demoFromTitle && !SaveWorld())
                                   {
                                       glfwSetWindowShouldClose(window, GLFW_FALSE);
                                   }
                               });

    if (glewInit() != GLEW_OK || !InitializeRenderer())
    {
        MessageBoxW(
            nullptr,
            L"그래픽 초기화에 실패했습니다. 그래픽 드라이버를 확인한 뒤 다시 실행해 주세요.",
            L"한 달의 이웃 · 실행 안내",
            MB_OK | MB_ICONERROR);
        std::cerr << "프로토타입 렌더러를 초기화하지 못했습니다." << std::endl;
        ReleaseRenderer();
        glfwDestroyWindow(g_Window);
        glfwTerminate();
        g_FrameProfiler.Shutdown();
        return 1;
    }

    std::string artError;
    if (!g_StylizedRenderer.Initialize(artError,
                                       []()
                                       {
                                           g_FrameProfiler.RecordDrawCall();
                                       }))
    {
        g_FrameProfiler.Event("stylized_renderer_error=" + artError);
        MessageBoxA(nullptr, artError.c_str(), "3D graphics initialization", MB_OK | MB_ICONERROR);
        ReleaseRenderer();
        glfwDestroyWindow(g_Window);
        glfwTerminate();
        return 1;
    }

    g_FrameProfiler.Event(std::string("gpu_vendor=") +
                          reinterpret_cast<const char *>(glGetString(GL_VENDOR)));
    g_FrameProfiler.Event(std::string("gpu_renderer=") +
                          reinterpret_cast<const char *>(glGetString(GL_RENDERER)));
    g_FrameProfiler.Event(std::string("gl_version=") +
                          reinterpret_cast<const char *>(glGetString(GL_VERSION)));
    g_FrameProfiler.Event("geometry_revision=" + g_GeometryRevision);

    g_FrameProfiler.Event("window_backend=GLFW-3.4 swap_interval=1 presentation=16:9");
    glfwSetKeyCallback(g_Window,
                       [](GLFWwindow *, int key, int, int action, int)
                       {
                           if (action == GLFW_REPEAT)
                           {
                               return;
                           }
                           unsigned char ascii = 0;
                           if (key >= GLFW_KEY_A && key <= GLFW_KEY_Z)
                           {
                               ascii = static_cast<unsigned char>('a' + key - GLFW_KEY_A);
                           }
                           else if (key >= GLFW_KEY_0 && key <= GLFW_KEY_9)
                           {
                               ascii = static_cast<unsigned char>('0' + key - GLFW_KEY_0);
                           }
                           else if (key == GLFW_KEY_SPACE)
                           {
                               ascii = ' ';
                           }
                           else if(key==GLFW_KEY_ENTER || key==GLFW_KEY_KP_ENTER) ascii='\r';
                           else if (key == GLFW_KEY_TAB)
                           {
                               ascii = '\t';
                           }
                           else if (key == GLFW_KEY_ESCAPE)
                           {
                               ascii = 27;
                           }

                           if (action == GLFW_RELEASE)
                           {
                               if (ascii)
                               {
                                   keys[ascii] = false;
                               }
                               if (key == GLFW_KEY_UP)
                               {
                                   keys['w'] = false;
                               }
                               if (key == GLFW_KEY_DOWN)
                               {
                                   keys['s'] = false;
                               }
                               if (key == GLFW_KEY_LEFT)
                               {
                                   keys['a'] = false;
                               }
                               if (key == GLFW_KEY_RIGHT)
                               {
                                   keys['d'] = false;
                               }
                               return;
                           }
                           if (ascii)
                           {
                               KeyInput(ascii, 0, 0);
                           }
                           else
                           {
                               SpecialKeyInput(key, 0, 0);
                           }
                       });
    g_PlayerX = 0;
    g_PlayerY = 0;
    titleHasSave=LoadWorld();
    titleOpen=true;titleConfirmNew=false;titleSelection=titleHasSave?0:1;
    InitializeScene();
    g_FrameProfiler.Event(g_Audio.Initialize()?"audio=original_score_winmm":"audio=unavailable_silent_fallback");
    RefreshMonitoring(true);
    wchar_t monitorPortText[16] = {};
    unsigned short monitorPort = 8765;
    const DWORD monitorPortLength =
        GetEnvironmentVariableW(L"GAME_MONITOR_PORT", monitorPortText, 16);
    if (monitorPortLength > 0 && monitorPortLength < 16)
    {
        wchar_t *portEnd = nullptr;
        const unsigned long configured = std::wcstoul(monitorPortText, &portEnd, 10);
        if (portEnd != monitorPortText && *portEnd == L'\0' && configured > 0 &&
            configured <= 65535)
        {
            monitorPort = static_cast<unsigned short>(configured);
        }
        else
        {
            std::printf(
                "[모니터링] 잘못된 GAME_MONITOR_PORT 값입니다. 기본 포트 8765를 사용합니다.\n");
        }
    }
    else if (monitorPortLength >= 16)
    {
        std::printf(
            "[모니터링] GAME_MONITOR_PORT 값이 너무 깁니다. 기본 포트 8765를 사용합니다.\n");
    }
    g_WorldMonitor.Start(baseDirectory, monitorPort);
    RefreshMonitoring(true);
    while (!glfwWindowShouldClose(g_Window))
    {
        glfwPollEvents();
        if (glfwWindowShouldClose(g_Window))
        {
            break;
        }
        if (g_FramebufferWidth <= 0 || g_FramebufferHeight <= 0 ||
            glfwGetWindowAttrib(g_Window, GLFW_ICONIFIED))
        {
            g_Audio.Suspend(true);
            glfwWaitEventsTimeout(0.05);
            g_PreviousFrameTime = glfwGetTime();
            continue;
        }
        g_Audio.Suspend(!glfwGetWindowAttrib(g_Window,GLFW_FOCUSED));
        Idle();
        RenderScene();
    }

    g_WorldMonitor.Stop();
    g_Audio.Shutdown();
    ReleaseRenderer();
    glfwDestroyWindow(g_Window);
    g_Window = nullptr;
    glfwTerminate();
    g_FrameProfiler.Shutdown();
    return 0;
}

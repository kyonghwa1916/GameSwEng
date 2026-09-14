#include "stdafx.h"

#include <cmath>
#include <iostream>
#include <cstdio>
#include <fstream>
#include <string>
#include <algorithm>c
#include <map>
#include <vector>
#include <windows.h>

#include "Dependencies\\glew.h"
#include "Dependencies\\freeglut.h"

namespace
{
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

GLuint g_ShaderProgram = 0;
GLuint g_PostProcessProgram = 0;
GLuint g_SquareVbo = 0;
GLuint g_SceneFramebuffer = 0;
GLuint g_SceneTexture = 0;
float g_PlayerX = -340.0f;
float g_PlayerY = -120.0f;
float g_RainOffset = 0.0f;
const char *kVertexShader = R"(
#version 330
in vec2 a_Position;
uniform vec4 u_Transform;
void main()
{
    gl_Position = vec4(a_Position * u_Transform.zw + u_Transform.xy, 0.0, 1.0);
}
)";

const char *kFragmentShader = R"(
#version 330
layout(location = 0) out vec4 FragColor;
uniform vec4 u_Color;
void main()
{
    FragColor = u_Color;
}
)";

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
uniform float u_Memory;
uniform float u_Effects;

void main()
{
    vec2 pixelUv = (floor(v_Uv * vec2(640.0, 360.0)) + 0.5) / vec2(640.0, 360.0);
    vec3 center = texture(u_Scene, pixelUv).rgb;
    vec2 fromCenter = v_Uv - vec2(0.5);
    float edgeAmount = smoothstep(0.16, 0.50, dot(fromCenter, fromCenter));

    // The blur is only mixed in at the edge, keeping the player and nearby details crisp.
    vec2 blurOffset = u_InvResolution * (2.0 + edgeAmount * 5.0);
    vec3 blurred = center * 0.28;
    blurred += texture(u_Scene, v_Uv + vec2( blurOffset.x, 0.0)).rgb * 0.12;
    blurred += texture(u_Scene, v_Uv + vec2(-blurOffset.x, 0.0)).rgb * 0.12;
    blurred += texture(u_Scene, v_Uv + vec2(0.0,  blurOffset.y)).rgb * 0.12;
    blurred += texture(u_Scene, v_Uv + vec2(0.0, -blurOffset.y)).rgb * 0.12;
    blurred += texture(u_Scene, v_Uv + blurOffset).rgb * 0.06;
    blurred += texture(u_Scene, v_Uv - blurOffset).rgb * 0.06;
    blurred += texture(u_Scene, v_Uv + vec2(blurOffset.x, -blurOffset.y)).rgb * 0.06;
    blurred += texture(u_Scene, v_Uv + vec2(-blurOffset.x, blurOffset.y)).rgb * 0.06;
    vec3 color = mix(center, blurred, edgeAmount * 0.18 * u_Effects);

    // Filmic-style exposure mapping prevents bright lamps from becoming flat white.
    color = vec3(1.0) - exp(-color * u_Exposure);
    color = pow(color, vec3(1.0 / 2.2));

    float vignette = 1.0 - smoothstep(0.16, 0.50, dot(fromCenter, fromCenter));
    color *= mix(1.0, mix(0.42, 1.0, vignette), u_Effects);
    color = floor(color * 15.0 + 0.5) / 15.0;
    if(u_Effects < 0.5) color = clamp(texture(u_Scene, v_Uv).rgb, 0.0, 1.0);
    float luminance = dot(color, vec3(0.2126, 0.7152, 0.0722));
    color = mix(color, vec3(luminance), u_Memory * 0.85);
    FragColor = vec4(color, 1.0);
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
    GLuint vertexShader = CompileShader(GL_VERTEX_SHADER, kVertexShader);
    GLuint fragmentShader = CompileShader(GL_FRAGMENT_SHADER, kFragmentShader);
    if (vertexShader == 0 || fragmentShader == 0)
    {
        return false;
    }

    g_ShaderProgram = glCreateProgram();
    glAttachShader(g_ShaderProgram, vertexShader);
    glAttachShader(g_ShaderProgram, fragmentShader);
    glLinkProgram(g_ShaderProgram);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    GLint linked = GL_FALSE;
    glGetProgramiv(g_ShaderProgram, GL_LINK_STATUS, &linked);
    if (linked == GL_FALSE)
    {
        std::cerr << "장면 셰이더 연결에 실패했습니다." << std::endl;
        return false;
    }

    const float square[] = {
        -1.0f, -1.0f, -1.0f, 1.0f, 1.0f, 1.0f, -1.0f, -1.0f, 1.0f, 1.0f, 1.0f, -1.0f};
    glGenBuffers(1, &g_SquareVbo);
    glBindBuffer(GL_ARRAY_BUFFER, g_SquareVbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(square), square, GL_STATIC_DRAW);

    GLuint postVertexShader = CompileShader(GL_VERTEX_SHADER, kPostProcessVertexShader);
    GLuint postFragmentShader = CompileShader(GL_FRAGMENT_SHADER, kPostProcessFragmentShader);
    if (postVertexShader == 0 || postFragmentShader == 0)
    {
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

void DrawBox(float worldX, float worldY, float halfWidth, float halfHeight, Color color)
{
    const float cameraX = g_PlayerX;
    const float cameraY = g_PlayerY;
    const float centerX = (worldX - cameraX) * 2.0f / kWindowWidth;
    const float centerY = (worldY - cameraY) * 2.0f / kWindowHeight;
    const float scaleX = halfWidth * 2.0f / kWindowWidth;
    const float scaleY = halfHeight * 2.0f / kWindowHeight;

    glUseProgram(g_ShaderProgram);
    glUniform4f(
        glGetUniformLocation(g_ShaderProgram, "u_Transform"), centerX, centerY, scaleX, scaleY);
    glUniform4f(glGetUniformLocation(g_ShaderProgram, "u_Color"), color.r, color.g, color.b, 1.0f);

    GLint position = glGetAttribLocation(g_ShaderProgram, "a_Position");
    glEnableVertexAttribArray(position);
    glBindBuffer(GL_ARRAY_BUFFER, g_SquareVbo);
    glVertexAttribPointer(position, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 2, 0);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glDisableVertexAttribArray(position);
}

#include "KoreanText.inl"

void DrawPlayer();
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

void DrawPlayer()
{
    DrawBox(g_PlayerX + 8.0f, g_PlayerY - 13.0f, 17.0f, 8.0f, {0.03f, 0.04f, 0.07f});
    DrawBox(g_PlayerX, g_PlayerY, 13.0f, 21.0f, {0.72f, 0.18f, 0.20f});
    DrawBox(g_PlayerX, g_PlayerY + 26.0f, 9.0f, 9.0f, {0.96f, 0.78f, 0.61f});
}

void ApplyPostProcess()
{
    glUseProgram(g_PostProcessProgram);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, g_SceneTexture);
    glUniform1i(glGetUniformLocation(g_PostProcessProgram, "u_Scene"), 0);
    glUniform2f(glGetUniformLocation(g_PostProcessProgram, "u_InvResolution"),
                1.0f / kWindowWidth,
                1.0f / kWindowHeight);
    glUniform1f(glGetUniformLocation(g_PostProcessProgram, "u_Exposure"), 1.35f);
    glUniform1f(glGetUniformLocation(g_PostProcessProgram, "u_Memory"),
                InMemoryScene() ? 1.0f : 0.0f);
    glUniform1f(glGetUniformLocation(g_PostProcessProgram, "u_Effects"), postFx ? 1.0f : 0.0f);

    GLint position = glGetAttribLocation(g_PostProcessProgram, "a_Position");
    glEnableVertexAttribArray(position);
    glBindBuffer(GL_ARRAY_BUFFER, g_SquareVbo);
    glVertexAttribPointer(position, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 2, 0);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glDisableVertexAttribArray(position);
}

void RenderScene()
{
    glBindFramebuffer(GL_FRAMEBUFFER, g_SceneFramebuffer);
    glClearColor(0.025f, 0.035f, 0.08f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glViewport(0, 0, kWindowWidth, kWindowHeight);
    DrawWorld();
    if (rain)
    {
        DrawRain();
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, glutGet(GLUT_WINDOW_WIDTH), glutGet(GLUT_WINDOW_HEIGHT));
    glClear(GL_COLOR_BUFFER_BIT);
    if (postFx || InMemoryScene())
    {
        ApplyPostProcess();
    }
    else
    {
        glBindFramebuffer(GL_READ_FRAMEBUFFER, g_SceneFramebuffer);
        glBlitFramebuffer(0,
                          0,
                          kWindowWidth,
                          kWindowHeight,
                          0,
                          0,
                          glutGet(GLUT_WINDOW_WIDTH),
                          glutGet(GLUT_WINDOW_HEIGHT),
                          GL_COLOR_BUFFER_BIT,
                          GL_LINEAR);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }
    DrawWorldLabels();
    HudWorld();
    if (!confirmReset)
    {
        DrawTutorial();
    }
    glutSwapBuffers();
}

void Idle()
{
    static int previous = glutGet(GLUT_ELAPSED_TIME);
    int now = glutGet(GLUT_ELAPSED_TIME);
    float dt = (std::min)(0.05f, (now - previous) / 1000.0f);
    previous = now;
    TickWorld(dt);
    g_RainOffset += dt * 220;
    if (g_RainOffset >= 860.0f)
    {
        g_RainOffset = 0.0f;
    }
    glutPostRedisplay();
}

void KeyInput(unsigned char key, int, int)
{
    if (key >= 'A' && key <= 'Z')
    {
        key += 'a' - 'A';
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
    if (tutorialStage < 8)
    {
        if (key == ' ')
        {
            TutorialInteract();
            return;
        }
        if (key == 27)
        {
            SaveWorld();
            glutLeaveMainLoop();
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
        else if (memoryView >= 0)
        {
            memoryView = -1;
        }
        else if (pendingChoice >= 0)
        {
            pendingChoice = -1;
        }
        else
        {
            SaveWorld();
            glutLeaveMainLoop();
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
            if (progress[tracked].stage >= 2)
            {
                memoryView = tracked;
                journal = false;
            }
        }
        return;
    }
    if (key == ' ')
    {
        QuestInteract();
        return;
    }
    if (key == '1' || key == '2')
    {
        QuestChoice(key - '0');
    }
    if (memoryView >= 0 || pendingChoice >= 0)
    {
        return;
    }
    if (key == 'q')
    {
        AttackWorld(true);
    }
    if (key == 'u')
    {
        if (coins >= 40 && weapon < 3)
        {
            coins -= 40;
            ++weapon;
            sprintf_s(notice, "장비를 강화했습니다. 공격력이 증가합니다.");
        }
        else
        {
            sprintf_s(notice, "강화에는 화폐 40이 필요합니다. 최대 강화는 +3입니다.");
        }
    }
    if (key == 'r')
    {
        rain = !rain;
    }
    if (key == 'p')
    {
        postFx = !postFx;
    }
}

void SpecialKeyInput(int key, int, int)
{
    if (key == GLUT_KEY_F8)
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
    if (key == GLUT_KEY_F5)
    {
        SaveWorld();
        return;
    }
    if (key == GLUT_KEY_F9)
    {
        LoadWorld();
        return;
    }
    if (key == GLUT_KEY_UP)
    {
        keys['w'] = true;
    }
    if (key == GLUT_KEY_DOWN)
    {
        keys['s'] = true;
    }
    if (key == GLUT_KEY_LEFT)
    {
        keys['a'] = true;
    }
    if (key == GLUT_KEY_RIGHT)
    {
        keys['d'] = true;
    }
}
} // namespace

int main(int argc, char **argv)
{
    glewExperimental = GL_TRUE;
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitContextVersion(3, 3);
    glutInitContextProfile(GLUT_COMPATIBILITY_PROFILE);
    glutInitWindowSize(kWindowWidth, kWindowHeight);
    glutCreateWindow(" ");
    // freeglut's narrow window-title API uses the system code page; set UTF-16 directly.
    SetWindowTextW(WindowFromDC(wglGetCurrentDC()), L"마지막 불빛 도시 — 의뢰, 기억, 인연");

    if (glewInit() != GLEW_OK || !InitializeRenderer())
    {
        std::cerr << "프로토타입 렌더러를 초기화하지 못했습니다." << std::endl;
        return 1;
    }

    glutDisplayFunc(RenderScene);
    glutCloseFunc(
        []()
        {
            ReleaseUiFont();
        });
    glutIgnoreKeyRepeat(1);
    glutKeyboardUpFunc(
        [](unsigned char key, int, int)
        {
            if (key >= 'A' && key <= 'Z')
            {
                key += 'a' - 'A';
            }
            keys[key] = false;
        });
    glutSpecialUpFunc(
        [](int key, int, int)
        {
            if (key == GLUT_KEY_UP)
            {
                keys['w'] = false;
            }
            if (key == GLUT_KEY_DOWN)
            {
                keys['s'] = false;
            }
            if (key == GLUT_KEY_LEFT)
            {
                keys['a'] = false;
            }
            if (key == GLUT_KEY_RIGHT)
            {
                keys['d'] = false;
            }
        });
    g_PlayerX = 0;
    g_PlayerY = 0;
    LoadWorld();
    glutIdleFunc(Idle);
    glutKeyboardFunc(KeyInput);
    glutSpecialFunc(SpecialKeyInput);
    glutMainLoop();

    if (g_SquareVbo != 0)
    {
        glDeleteBuffers(1, &g_SquareVbo);
    }
    if (g_ShaderProgram != 0)
    {
        glDeleteProgram(g_ShaderProgram);
    }
    if (g_PostProcessProgram != 0)
    {
        glDeleteProgram(g_PostProcessProgram);
    }
    if (g_SceneTexture != 0)
    {
        glDeleteTextures(1, &g_SceneTexture);
    }
    if (g_SceneFramebuffer != 0)
    {
        glDeleteFramebuffers(1, &g_SceneFramebuffer);
    }
    return 0;
}

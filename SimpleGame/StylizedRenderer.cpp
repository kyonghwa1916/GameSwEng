#include "stdafx.h"
#include "StylizedRenderer.h"
#include <windows.h>
#include <cmath>
#include <algorithm>
#include <cstring>
#include <cstdint>

namespace game
{
constexpr float CameraZoom::Default;
constexpr float CameraZoom::Minimum;
constexpr float CameraZoom::Maximum;

namespace
{
using Matrix = std::array<float, 16>;

struct V
{
    float x, y, z;
};

V Sub(V a, V b)
{
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}

V Cross(V a, V b)
{
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

float Dot(V a, V b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

V Unit(V v)
{
    float d = std::sqrt(Dot(v, v));
    return {v.x / d, v.y / d, v.z / d};
}

Matrix Identity()
{
    return {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
}

Matrix Multiply(const Matrix &a, const Matrix &b)
{
    Matrix m{};
    for (int c = 0; c < 4; ++c)
    {
        for (int r = 0; r < 4; ++r)
        {
            for (int k = 0; k < 4; ++k)
            {
                m[c * 4 + r] += a[k * 4 + r] * b[c * 4 + k];
            }
        }
    }
    return m;
}

Matrix Look(V eye, V center)
{
    V f = Unit(Sub(center, eye)), r = Unit(Cross(f, {0, 0, 1})), u = Cross(r, f);
    return {r.x,
            u.x,
            -f.x,
            0,
            r.y,
            u.y,
            -f.y,
            0,
            r.z,
            u.z,
            -f.z,
            0,
            -Dot(r, eye),
            -Dot(u, eye),
            Dot(f, eye),
            1};
}

Matrix Ortho(float w, float h, float nearZ, float farZ)
{
    Matrix m{};
    m[0] = 1 / w;
    m[5] = 1 / h;
    m[10] = -2 / (farZ - nearZ);
    m[14] = -(farZ + nearZ) / (farZ - nearZ);
    m[15] = 1;
    return m;
}

Matrix Model(const ArtInstance &i)
{
    const float c = std::cos(i.yaw), s = std::sin(i.yaw);
    return {c * i.sx, s * i.sx, 0, 0, -s * i.sy, c * i.sy, 0, 0, 0, 0, i.sz, 0, i.x, i.y, i.z, 1};
}

const char *vertex = R"(#version 330
layout(location=0) in vec3 a_Position;
layout(location=1) in vec3 a_Normal;
layout(location=2) in vec3 a_Color;
layout(location=3) in float a_Ao;
layout(location=4) in vec4 a_Bones;
layout(location=5) in vec4 a_Weights;
uniform mat4 u_Camera,u_Light,u_Model;
uniform float u_Walk,u_Phase;
out vec3 v_Normal,v_Color,v_World;
out float v_Ao;
out vec4 v_Shadow;
void main(){
    vec3 p=a_Position,n=a_Normal;
    // Read the original rigid body-part identity from the existing asset metadata.
    // Geometry, weights and the Blender library remain unchanged; no skin/IK is applied.
    float bone=a_Bones.x;
    float part=bone<1.5?0.0:bone<2.5?5.0:bone<5.5?3.0:bone<8.5?4.0:bone<11.5?1.0:2.0;
    if(part>.5 && part<4.5){
        bool leg=part<2.5;
        float side=(part==1.0||part==3.0)?-1.0:1.0;
        float angle=sin(u_Phase)*u_Walk*side*(leg?.42:-.32);
        vec3 pivot=vec3(side*(leg?.082:.208),0,leg?.39:.64);
        mat3 turn=mat3(1,0,0,0,cos(angle),sin(angle),0,-sin(angle),cos(angle));
        p=pivot+turn*(p-pivot);n=turn*n;
    }
    p.z+=abs(sin(u_Phase))*u_Walk*.012;
    vec4 world=u_Model*vec4(p,1);
    v_Normal=normalize(transpose(inverse(mat3(u_Model)))*n);
    v_Color=a_Color;v_Ao=a_Ao;v_World=world.xyz;v_Shadow=u_Light*world;
    gl_Position=u_Camera*world;
})";
const char *fragment = R"(#version 330
in vec3 v_Normal,v_Color,v_World;in float v_Ao;in vec4 v_Shadow;
uniform sampler2D u_Shadow;
uniform vec3 u_Tint;
uniform float u_Daylight,u_Rain;
layout(location=0) out vec4 color;
float shadow(){
    vec3 p=v_Shadow.xyz/v_Shadow.w*.5+.5;
    if(p.x<0||p.x>1||p.y<0||p.y>1||p.z>1)return 1;
    float bias=max(.00035,.0012*(1-dot(normalize(v_Normal),normalize(vec3(-8,-10,16)))));
    float total=0;
    for(int x=-2;x<=2;x++)for(int y=-2;y<=2;y++){
        float d=texture(u_Shadow,p.xy+vec2(x,y)/2048.0*1.25).r;
        total+=p.z-bias<=d?1.0:0.0;
    }
    return total/25.0;
}
void main(){
    vec3 n=normalize(v_Normal);
    float diffuse=max(0,(dot(n,normalize(vec3(-8,-10,16)))+.22)/1.22);
    diffuse=smoothstep(0,1,diffuse)*.8+.12;
    vec3 ambient=mix(vec3(.35,.40,.29),vec3(.54,.59,.46),n.z*.5+.5);
    vec3 sun=vec3(1.0,.89,.68)*diffuse*shadow()*.72;
    vec3 light=(ambient*v_Ao+sun)*mix(.69,1.0,u_Daylight);
    // Broad, restrained pigment variation, never photographic surface noise.
    float pigment=1+.013*sin(v_World.x*2.1+v_World.y*.9)*sin(v_World.y*3.2);
    vec3 c=v_Color*u_Tint*light*pigment;
    c=mix(c,c*vec3(.95,.99,1.02),u_Rain*.12);
    color=vec4(c,1);
})";

GLuint Program(const char *vs, const char *fs, std::string &error)
{
    GLuint shaders[2] = {};
    GLenum types[] = {GL_VERTEX_SHADER, GL_FRAGMENT_SHADER};
    const char *src[] = {vs, fs};
    for (int i = 0; i < 2; ++i)
    {
        shaders[i] = glCreateShader(types[i]);
        glShaderSource(shaders[i], 1, &src[i], nullptr);
        glCompileShader(shaders[i]);
        GLint ok;
        glGetShaderiv(shaders[i], GL_COMPILE_STATUS, &ok);
        if (!ok)
        {
            char msg[4096] = {};
            glGetShaderInfoLog(shaders[i], 4096, nullptr, msg);
            error = msg;
            for (auto s : shaders)
            {
                if (s)
                {
                    glDeleteShader(s);
                }
            }
            return 0;
        }
    }
    GLuint p = glCreateProgram();
    for (auto s : shaders)
    {
        glAttachShader(p, s);
    }
    glLinkProgram(p);
    for (auto s : shaders)
    {
        glDeleteShader(s);
    }
    GLint ok;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok)
    {
        char msg[4096] = {};
        glGetProgramInfoLog(p, 4096, nullptr, msg);
        error = msg;
        glDeleteProgram(p);
        return 0;
    }
    return p;
}
} // namespace

bool StylizedRenderer::Initialize(std::string &error, std::function<void()> drawCounter)
{
    drawCounter_ = std::move(drawCounter);
    HRSRC resource = FindResourceW(nullptr, L"STYLIZED_MESHES", RT_RCDATA);
    if (!resource)
    {
        error = "Blender mesh resource missing";
        return false;
    }
    HGLOBAL data = LoadResource(nullptr, resource);
    const auto *p = static_cast<const unsigned char *>(LockResource(data));
    const auto *end = p + SizeofResource(nullptr, resource);
    if (end - p < 12 || std::memcmp(p, "LL3DPK02", 8))
    {
        error = "Invalid Blender pack";
        return false;
    }
    p += 8;
    auto read = [&](std::uint32_t &v)
    {
        if (end - p < 4)
        {
            return false;
        }
        std::memcpy(&v, p, 4);
        p += 4;
        return true;
    };
    std::uint32_t count;
    if (!read(count) || count > 128)
    {
        error = "Invalid mesh count";
        return false;
    }
    std::vector<float> vertices;
    for (std::uint32_t m = 0; m < count; ++m)
    {
        std::uint32_t length, n;
        if (!read(length) || length > 128 || end - p < length)
        {
            error = "Invalid mesh name";
            return false;
        }
        std::string name(reinterpret_cast<const char *>(p), length);
        p += length;
        if (!read(n) || n > 1000000 || end - p < static_cast<std::ptrdiff_t>(n) * 72 || n % 3)
        {
            error = "Invalid triangles";
            return false;
        }
        Mesh mesh;
        mesh.first = static_cast<GLint>(vertices.size() / 18);
        mesh.count = n;
        meshes_[name] = mesh;
        const auto old = vertices.size();
        vertices.resize(old + n * 18);
        std::memcpy(vertices.data() + old, p, n * 72);
        p += n * 72;
    }
    if (p != end)
    {
        error = "Trailing mesh bytes";
        return false;
    }
    program_ = Program(vertex, fragment, error);
    if (!program_)
    {
        return false;
    }
    depthProgram_ = Program(vertex, "#version 330\nvoid main(){}", error);
    if (!depthProgram_)
    {
        return false;
    }
    glGenVertexArrays(1, &vao_);
    glBindVertexArray(vao_);
    glGenBuffers(1, &vbo_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
    const int sizes[] = {3, 3, 3, 1, 4, 4}, offsets[] = {0, 3, 6, 9, 10, 14};
    for (int i = 0; i < 6; ++i)
    {
        glEnableVertexAttribArray(i);
        glVertexAttribPointer(i,
                              sizes[i],
                              GL_FLOAT,
                              GL_FALSE,
                              72,
                              reinterpret_cast<void *>(offsets[i] * sizeof(float)));
    }
    glBindVertexArray(0);
    glGenFramebuffers(1, &shadowFbo_);
    glGenTextures(1, &shadowTexture_);
    glBindTexture(GL_TEXTURE_2D, shadowTexture_);
    glTexImage2D(GL_TEXTURE_2D,
                 0,
                 GL_DEPTH_COMPONENT24,
                 2048,
                 2048,
                 0,
                 GL_DEPTH_COMPONENT,
                 GL_FLOAT,
                 nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    const float border[] = {1, 1, 1, 1};
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);
    glBindFramebuffer(GL_FRAMEBUFFER, shadowFbo_);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, shadowTexture_, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        error = "Shadow framebuffer incomplete";
        return false;
    }
    glGenRenderbuffers(1, &depthBuffer_);
    glBindRenderbuffer(GL_RENDERBUFFER, depthBuffer_);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, 1280, 720);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    camera_ = Identity();
    return true;
}

void StylizedRenderer::Render(const std::vector<ArtInstance> &instances,
                              GLuint target,
                              int width,
                              int height,
                              float focusX,
                              float focusY,
                              float hour,
                              bool rain)
{
    const auto now = std::chrono::steady_clock::now();
    if (previousRender_.time_since_epoch().count())
    {
        zoom_.Update((std::min)(.25f, std::chrono::duration<float>(now - previousRender_).count()));
    }
    previousRender_ = now;
    const V focus{focusX, focusY, .35f};
    camera_ = Multiply(Ortho(8.0f / zoom_.current, 4.5f / zoom_.current, .1f, 60),
                       Look({focus.x + 7, focus.y - 10, 14}, focus));
    // The shadow volume follows the camera through the continuous world.
    const Matrix light = Multiply(Ortho(16, 16, .1f, 65),
                                  Look({focus.x - 8, focus.y - 10, 20}, {focus.x, focus.y, 0}));
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glBindVertexArray(vao_);
    auto draw = [&](GLuint program, const Matrix &view)
    {
        glUseProgram(program);
        glUniformMatrix4fv(glGetUniformLocation(program, "u_Camera"), 1, GL_FALSE, view.data());
        glUniformMatrix4fv(glGetUniformLocation(program, "u_Light"), 1, GL_FALSE, light.data());
        for (const auto &i : instances)
        {
            const float radius = program == depthProgram_ ? 19.f : 13.f / zoom_.current + 4.f;
            if (std::hypot(i.x - focus.x, i.y - focus.y) > radius)
            {
                continue;
            }
            auto found = meshes_.find(i.mesh);
            if (found == meshes_.end())
            {
                continue;
            }
            const Matrix model = Model(i);
            glUniformMatrix4fv(glGetUniformLocation(program, "u_Model"), 1, GL_FALSE, model.data());
            glUniform1f(glGetUniformLocation(program, "u_Walk"), i.walk);
            glUniform1f(glGetUniformLocation(program, "u_Phase"), i.phase);
            glUniform3f(glGetUniformLocation(program, "u_Tint"), i.r, i.g, i.b);
            glDrawArrays(GL_TRIANGLES, found->second.first, found->second.count);
            if (drawCounter_)
            {
                drawCounter_();
            }
        }
    };
    glBindFramebuffer(GL_FRAMEBUFFER, shadowFbo_);
    glViewport(0, 0, 2048, 2048);
    glClear(GL_DEPTH_BUFFER_BIT);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(2, 4);
    draw(depthProgram_, light);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glBindFramebuffer(GL_FRAMEBUFFER, target);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depthBuffer_);
    glViewport(0, 0, width, height);
    glClearColor(.66f, .76f, .57f, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(program_);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, shadowTexture_);
    glUniform1i(glGetUniformLocation(program_, "u_Shadow"), 1);
    const float daylight = hour < 18 ? 1.f : (std::max)(.45f, 1 - (hour - 18) * .07f);
    glUniform1f(glGetUniformLocation(program_, "u_Daylight"), daylight);
    glUniform1f(glGetUniformLocation(program_, "u_Rain"), rain ? 1.f : 0.f);
    draw(program_, camera_);
    glBindVertexArray(0);
    glUseProgram(0);
    glDisable(GL_DEPTH_TEST);
    glActiveTexture(GL_TEXTURE0);
}

std::array<float, 2> StylizedRenderer::Project(float x, float y, float z) const
{
    return {camera_[0] * x + camera_[4] * y + camera_[8] * z + camera_[12],
            camera_[1] * x + camera_[5] * y + camera_[9] * z + camera_[13]};
}

void StylizedRenderer::Shutdown()
{
    if (vbo_)
    {
        glDeleteBuffers(1, &vbo_);
    }
    if (vao_)
    {
        glDeleteVertexArrays(1, &vao_);
    }
    if (program_)
    {
        glDeleteProgram(program_);
    }
    if (depthProgram_)
    {
        glDeleteProgram(depthProgram_);
    }
    if (shadowTexture_)
    {
        glDeleteTextures(1, &shadowTexture_);
    }
    if (shadowFbo_)
    {
        glDeleteFramebuffers(1, &shadowFbo_);
    }
    if (depthBuffer_)
    {
        glDeleteRenderbuffers(1, &depthBuffer_);
    }
    meshes_.clear();
    vao_ = vbo_ = program_ = depthProgram_ = shadowFbo_ = shadowTexture_ = depthBuffer_ = 0;
}
} // namespace game

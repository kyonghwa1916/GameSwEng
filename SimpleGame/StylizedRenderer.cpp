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
uniform float u_Walk,u_Phase,u_Sit;
out vec3 v_Normal,v_Color,v_World;
out float v_Ao;
out vec4 v_Shadow;
mat3 pitchRotation(float angle){
    float c=cos(angle),s=sin(angle);
    return mat3(1,0,0,0,c,s,0,-s,c);
}
void main(){
    vec3 p=a_Position,n=a_Normal;
    float bone=a_Bones.x;
    float part=bone<1.5?0.0:bone<2.5?5.0:bone<5.5?3.0:bone<8.5?4.0:bone<11.5?1.0:2.0;
    if(part>.5 && part<4.5){
        bool leg=part<2.5;
        float side=(part==1.0||part==3.0)?-1.0:1.0;
        float angle=sin(u_Phase)*u_Walk*side*(leg?.42:-.32);
        vec3 pivot=vec3(side*(leg?.082:.208),0,leg?.39:.64);
        if(leg && u_Walk>0){
            // Local forward is -Y. Flex during recovery and extend before contact.
            float swing=smoothstep(-.16,.94,-cos(u_Phase)*side)*u_Walk;
            float knee=.84*swing;
            angle-=.45*knee;
            float toe=-.15*swing;
            float ankle=toe-angle-knee;
            vec3 ankleJoint=vec3(side*.082,.010,.094);
            vec3 kneeJoint=vec3(side*.082,-.009,.234);
            mat3 footTurn=pitchRotation(ankle), shinTurn=pitchRotation(knee);
            vec3 shin=kneeJoint+shinTurn*(p-kneeJoint);
            vec3 foot=kneeJoint+shinTurn*(ankleJoint+footTurn*(p-ankleJoint)-kneeJoint);
            float base=side<0?9.:12.;
            vec4 shinMask=vec4(lessThan(abs(a_Bones-vec4(base+1.)),vec4(.5)));
            vec4 footMask=vec4(lessThan(abs(a_Bones-vec4(base+2.)),vec4(.5)));
            float sw=dot(shinMask,a_Weights),fw=dot(footMask,a_Weights);
            p=(1.-sw-fw)*p+sw*shin+fw*foot;
            n=(1.-sw-fw)*n+sw*(shinTurn*n)+fw*(shinTurn*footTurn*n);
            pivot=vec3(side*.082,.008,.405);
        }
        mat3 turn=pitchRotation(angle);
        p=pivot+turn*(p-pivot);n=turn*n;
    }
    // Blend the existing weighted legs into a seated pose, with bent knees.
    if(u_Sit>0 && part>.5 && part<2.5){
        vec3 hip=vec3((part==1.0?-1.0:1.0)*.082,0,.39);
        float a=-1.45*u_Sit;
        mat3 bend=mat3(1,0,0,0,cos(a),sin(a),0,-sin(a),cos(a));
        if(a_Position.z<.20){
            vec3 knee=vec3(hip.x,0,.20);
            float k=1.45*u_Sit;
            mat3 lower=mat3(1,0,0,0,cos(k),sin(k),0,-sin(k),cos(k));
            p=knee+lower*(p-knee);n=lower*n;
        }
        p=hip+bend*(p-hip);n=bend*n;
    }
    p.z+=u_Sit*.035;
    p.z+=abs(sin(u_Phase))*u_Walk*.012;
    vec4 world=u_Model*vec4(p,1);
    v_Normal=normalize(transpose(inverse(mat3(u_Model)))*n);
    v_Color=a_Color;v_Ao=a_Ao;v_World=world.xyz;v_Shadow=u_Light*world;
    gl_Position=u_Camera*world;
})";
const char *fragment = R"(#version 330
in vec3 v_Normal,v_Color,v_World;in float v_Ao;in vec4 v_Shadow;
uniform sampler2D u_Shadow;
uniform vec3 u_Tint,u_Sun;
uniform int u_FadeRoof,u_TransparentPass;
uniform vec2 u_Player;
uniform float u_Daylight,u_Rain,u_Glow,u_RoomLight;
layout(location=0) out vec4 color;
float shadow(){
    vec3 p=v_Shadow.xyz/v_Shadow.w*.5+.5;
    if(p.x<0||p.x>1||p.y<0||p.y>1||p.z>1)return 1;
    float bias=max(.00035,.0012*(1-dot(normalize(v_Normal),normalize(u_Sun))));
    float total=0;
    for(int x=-2;x<=2;x++)for(int y=-2;y<=2;y++){
        float d=texture(u_Shadow,p.xy+vec2(x,y)/2048.0*1.25).r;
        total+=p.z-bias<=d?1.0:0.0;
    }
    return total/25.0;
}
void main(){
    vec3 n=normalize(v_Normal);
    float diffuse=max(0,(dot(n,normalize(u_Sun))+.22)/1.22);
    diffuse=smoothstep(0,1,diffuse)*.8+.12;
    vec3 ambient=mix(vec3(.35,.40,.29),vec3(.54,.59,.46),n.z*.5+.5);
    vec3 sun=mix(vec3(.48,.60,.95),vec3(1.0,.89,.68),u_Daylight)*diffuse*shadow()*.72;
    vec3 light=(ambient*v_Ao+sun)*mix(.28,1.0,max(u_Daylight,u_RoomLight));
    // Broad, restrained pigment variation, never photographic surface noise.
    float pigment=1+.013*sin(v_World.x*2.1+v_World.y*.9)*sin(v_World.y*3.2);
    vec3 c=v_Color*u_Tint*light*pigment;
    c=mix(c,c*vec3(.95,.99,1.02),u_Rain*.12);
    vec2 ray=vec2(7,-10), delta=v_World.xy-u_Player;
    float t=dot(delta,ray)/dot(ray,ray);
    float h=v_World.z-13.65*t;
    bool coversPlayer=t>0 && length(delta-t*ray)<.30 && h>-.08 && h<1.05;
    bool faded=u_FadeRoof!=0 && (distance(v_Color,vec3(.55,.25,.14))<.01 || coversPlayer);
    if(faded != (u_TransparentPass!=0)) discard;
    color=vec4(mix(c,u_Tint,u_Glow),faded ? .22 : 1.0);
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

        const auto old = vertices.size();
        vertices.resize(old + n * 18);
        std::memcpy(vertices.data() + old, p, n * 72);
        if(name=="house" || name=="hall" || name=="shop")
        {
            // In the authored village pack the terracotta material marks the tiled roof.
            for(size_t v=old;v+54<=vertices.size();v+=54)
            {
                if(std::fabs(vertices[v+6]-.55f)+std::fabs(vertices[v+7]-.25f)+
                   std::fabs(vertices[v+8]-.14f)>.01f) continue;
                std::array<float,9> triangle{};
                for(int k=0;k<3;++k) std::copy_n(vertices.data()+v+k*18,3,triangle.data()+k*3);
                mesh.roofTriangles.push_back(triangle);
            }
        }
        meshes_[name]=std::move(mesh);
        p += n * 72;
    }
    if (p != end)
    {
        error = "Trailing mesh bytes";
        return false;
    }
    auto box=[&](float x,float y,float z,float w,float d,float h,float r,float g,float b) {
        const float p[8][3]={{x-w/2,y-d/2,z},{x+w/2,y-d/2,z},{x+w/2,y+d/2,z},{x-w/2,y+d/2,z},{x-w/2,y-d/2,z+h},{x+w/2,y-d/2,z+h},{x+w/2,y+d/2,z+h},{x-w/2,y+d/2,z+h}};
        const int faces[6][4]={{0,3,2,1},{4,5,6,7},{0,1,5,4},{1,2,6,5},{2,3,7,6},{3,0,4,7}};
        const float normals[6][3]={{0,0,-1},{0,0,1},{0,-1,0},{1,0,0},{0,1,0},{-1,0,0}};
        for(int f=0;f<6;++f) for(int c:{0,1,2,0,2,3}) {
            const auto &v=p[faces[f][c]];
            const float data[]={v[0],v[1],v[2],normals[f][0],normals[f][1],normals[f][2],r,g,b,.94f,0,0,0,0,1,0,0,0};
            vertices.insert(vertices.end(),data,data+18);
        }
    };
    auto roomMesh=[&](const std::string &name,const std::function<void()> &build) {
        Mesh m;m.first=static_cast<GLint>(vertices.size()/18);build();
        m.count=static_cast<GLsizei>(vertices.size()/18-m.first);meshes_[name]=m;
    };
    roomMesh("room_floor",[&] {
        for(int i=0;i<15;++i) box(-1.82f+i*.26f,0,0,.25f,1.5f,.04f,.70f+(i%2)*.02f,.57f,.39f);
    });
    roomMesh("room_walls",[&] {
        box(0,.75f,0,4.02f,.10f,1.25f,.81f,.83f,.70f);
        for(float side:{-1.f,1.f}) box(side*1.96f,0,0,.10f,1.5f,.75f,.81f,.83f,.70f);
        box(0,.68f,.07f,3.9f,.045f,.10f,.44f,.34f,.22f);
        box(0,.68f,1.13f,3.9f,.045f,.06f,.56f,.43f,.28f);
    });
    roomMesh("room_rug",[&] {
        box(0,0,.05f,1.25f,.44f,.012f,.37f,.52f,.43f);
        box(0,0,.065f,1.14f,.34f,.005f,.63f,.68f,.49f);
    });
    roomMesh("room_table",[&] {
        box(0,0,.48f,1.3f,.43f,.07f,.64f,.43f,.25f);
        for(float x:{-.53f,.53f}) for(float y:{-.13f,.13f}) box(x,y,0,.07f,.07f,.48f,.43f,.29f,.18f);
        box(-.25f,0,.55f,.28f,.19f,.018f,.92f,.87f,.69f);
        box(.24f,0,.55f,.12f,.12f,.10f,.72f,.79f,.66f);
    });
    for (bool squash : {false,true}) roomMesh(squash ? "squash_soup" : "radish_soup",[&] {
        box(0,0,0,.13f,.13f,.035f,.62f,.70f,.63f);
        box(0,0,.035f,.17f,.17f,.045f,.93f,.90f,.76f);
        box(0,0,.08f,.14f,.14f,.008f,.93f,squash?.57f:.82f,squash?.21f:.61f);
        box(.022f,.013f,.088f,.032f,.027f,.008f,.32f,.53f,.25f);
    });
    roomMesh("room_shelf",[&] {
        box(0,.10f,0,.56f,.04f,.85f,.46f,.33f,.22f);
        for(float x:{-.27f,.27f}) box(x,0,0,.045f,.26f,.86f,.50f,.36f,.23f);
        for(int level=0;level<4;++level) {
            box(0,0,level*.27f,.56f,.26f,.035f,.63f,.46f,.29f);
            if(level<3) for(int n=0;n<5;++n) box(-.20f+n*.1f,0,level*.27f+.04f,.065f,.15f,.18f,.42f+(n%3)*.12f,.40f+(n%2)*.12f,.30f+(n%2)*.15f);
        }
    });
    for(const std::string name:{"room_cabinet","room_counter"}) roomMesh(name,[&] {
        box(0,0,0,.72f,.26f,.56f,.57f,.63f,.48f);
        box(0,0,.56f,.76f,.29f,.035f,.83f,.80f,.68f);
        for(float x:{-.18f,.18f}) {box(x,-.14f,.08f,.33f,.02f,.4f,.67f,.71f,.56f);box(x,-.16f,.3f,.04f,.02f,.025f,.34f,.28f,.20f);}
        if(name=="room_counter") {
            box(-.16f,0,.595f,.23f,.19f,.012f,.38f,.49f,.51f);
            box(-.16f,.09f,.61f,.035f,.035f,.12f,.67f,.71f,.67f);
            box(.18f,0,.595f,.20f,.19f,.025f,.29f,.32f,.29f);
            box(.18f,0,.62f,.12f,.12f,.07f,.49f,.53f,.45f);
        }
    });
    roomMesh("room_bed",[&] {
        box(0,0,0,.72f,.26f,.14f,.55f,.40f,.27f);
        box(0,0,.14f,.70f,.25f,.08f,.89f,.86f,.72f);
        box(-.24f,0,.22f,.18f,.23f,.04f,.96f,.93f,.82f);
        box(.12f,0,.22f,.42f,.25f,.025f,.40f,.61f,.54f);
    });
    roomMesh("room_window",[&] {
        box(0,0,0,.86f,.045f,.43f,.47f,.35f,.22f);
        box(0,-.025f,.035f,.76f,.02f,.35f,.60f,.77f,.76f);
        box(0,-.04f,0,.035f,.025f,.43f,.85f,.80f,.64f);
        box(0,-.04f,.20f,.86f,.025f,.035f,.85f,.80f,.64f);
    });
    Mesh sphere;
    sphere.first=static_cast<GLint>(vertices.size()/18);
    auto sphereVertex=[&](float latitude,float longitude) {
        const float x=std::cos(latitude)*std::cos(longitude),y=std::cos(latitude)*std::sin(longitude),z=std::sin(latitude);
        const float v[]={x*.45f,y*.45f,z*.45f,x,y,z,1,1,1,1,0,0,0,0,1,0,0,0};
        vertices.insert(vertices.end(),v,v+18);
    };
    for(int row=0;row<8;++row) for(int col=0;col<16;++col) {
        const float a=-1.5707963f+row*3.14159265f/8,b=a+3.14159265f/8;
        const float c=col*6.2831853f/16,d=c+6.2831853f/16;
        sphereVertex(a,c);sphereVertex(b,c);sphereVertex(b,d);
        sphereVertex(a,c);sphereVertex(b,d);sphereVertex(a,d);
    }
    sphere.count=static_cast<GLsizei>(vertices.size()/18-sphere.first);
    meshes_["sun"]=sphere;meshes_["moon"]=sphere;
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
                              bool rain, float indoorLight)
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
    const float angle=(hour-6)*3.14159265f/12;
    const float altitude=std::sin(angle);
    const float direction=altitude>=0?1.f:-1.f;
    const V sun{std::cos(angle)*18*direction,-8, (std::max)(.8f,std::fabs(altitude)*22)};
    // The shadow volume follows the camera through the continuous world.
    const Matrix light = Multiply(Ortho(16, 16, .1f, 65),
                                  Look({focus.x+sun.x, focus.y+sun.y, sun.z}, {focus.x, focus.y, 0}));
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glBindVertexArray(vao_);
    const auto player=std::find_if(instances.begin(),instances.end(),
        [](const ArtInstance &i){return i.mesh=="player";});
    std::vector<const ArtInstance*> occluders;
    if(player!=instances.end())
    {
        for(const auto &i : instances)
        {
            if(std::hypot(i.x-player->x,i.y-player->y)>8 || i.sx<.01f) continue;
            auto found=meshes_.find(i.mesh);
            if(found==meshes_.end() || found->second.roofTriangles.empty()) continue;
            const Matrix model=Model(i);
            auto project=[&](const float* v)->V{
                const float x=model[0]*v[0]+model[4]*v[1]+model[8]*v[2]+model[12];
                const float y=model[1]*v[0]+model[5]*v[1]+model[9]*v[2]+model[13];
                const float z=model[2]*v[0]+model[6]*v[1]+model[10]*v[2]+model[14];
                // Project along the orthographic viewing ray onto the player's vertical plane.
                const float dx=x-player->x, dy=y-player->y;
                const float depth=(7*dx-10*dy)/149;
                return {(10*dx+7*dy)/std::sqrt(149.f),z-player->z-13.65f*depth,depth};
            };
            bool hit=false;
            for(const auto &tri:found->second.roofTriangles)
            {
                const V a=project(tri.data()), b=project(tri.data()+3), c=project(tri.data()+6);
                const float det=(b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
                if(std::fabs(det)<.000001f) continue;
                for(float x:{-.14f,0.f,.14f}) for(float y:{.10f,.50f,.90f})
                {
                    const float u=((x-a.x)*(c.y-a.y)-(y-a.y)*(c.x-a.x))/det;
                    const float v=((b.x-a.x)*(y-a.y)-(b.y-a.y)*(x-a.x))/det;
                    if(u>=0 && v>=0 && u+v<=1 && a.z+u*(b.z-a.z)+v*(c.z-a.z)>0) hit=true;
                }
                if(hit) break;
            }
            if(hit) occluders.push_back(&i);
        }
    }
    auto draw = [&](GLuint program, const Matrix &view, bool transparent=false)
    {
        glUseProgram(program);
        glUniform1i(glGetUniformLocation(program,"u_TransparentPass"),transparent);
        if(player!=instances.end()) glUniform2f(glGetUniformLocation(program,"u_Player"),player->x,player->y);
        glUniformMatrix4fv(glGetUniformLocation(program, "u_Camera"), 1, GL_FALSE, view.data());
        glUniformMatrix4fv(glGetUniformLocation(program, "u_Light"), 1, GL_FALSE, light.data());
        for (const auto &i : instances)
        {
            const bool fade=std::find(occluders.begin(),occluders.end(),&i)!=occluders.end();
            if(transparent && !fade) continue;
            if(program==depthProgram_ && i.glow>0) continue;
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
            glUniform1i(glGetUniformLocation(program,"u_FadeRoof"),fade);
            const Matrix model = Model(i);
            glUniformMatrix4fv(glGetUniformLocation(program, "u_Model"), 1, GL_FALSE, model.data());
            glUniform1f(glGetUniformLocation(program, "u_Walk"), i.walk);
            glUniform1f(glGetUniformLocation(program, "u_Phase"), i.phase);
            glUniform1f(glGetUniformLocation(program, "u_Sit"), i.sit);
            glUniform3f(glGetUniformLocation(program, "u_Tint"), i.r, i.g, i.b);
            glUniform1f(glGetUniformLocation(program, "u_Glow"),i.glow);
            const bool indoors=i.mesh.find("room_")==0 || i.mesh=="player";
            glUniform1f(glGetUniformLocation(program,"u_RoomLight"),indoors?indoorLight:0);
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
    const float t=(std::max)(0.f,(std::min)(1.f,(altitude+.18f)/.45f));
    const float daylight=t*t*(3-2*t);
    glUniform3f(glGetUniformLocation(program_, "u_Sun"),sun.x,sun.y,sun.z);
    glUniform1f(glGetUniformLocation(program_, "u_Daylight"), daylight);
    glUniform1f(glGetUniformLocation(program_, "u_Rain"), rain ? 1.f : 0.f);
    draw(program_, camera_);
    if(!occluders.empty())
    {
        // Composite the nearest tile over the character only once.
        glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);
        draw(program_,camera_,true);
        glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
        glDepthFunc(GL_EQUAL);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        draw(program_,camera_,true);
        glDisable(GL_BLEND);
        glDepthFunc(GL_LEQUAL);
    }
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

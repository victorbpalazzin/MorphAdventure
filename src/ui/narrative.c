/* The menu uses the supplied artwork. Victory reuses gameplay portraits. */
#include "ui_internal.h"
#include "player/player.h"
#include "effects/boss_visual.h"
#include "raylib.h"
#include <math.h>
static Texture2D official_logo, victory_glade;
static Shader opening_shader, victory_shader;
static int opening_time_location=-1, opening_reveal_location=-1;
static int victory_time_location=-1;

static const char *ArtworkPath(const char *name)
{
    const char *path=TextFormat("%sassets/ui/%s",GetApplicationDirectory(),name);
    return FileExists(path)?path:TextFormat("assets/ui/%s",name);
}

void UiLoadArtwork(void)
{
    official_logo=LoadTexture(ArtworkPath("official-logo.png"));
    if(IsTextureValid(official_logo)){
        SetTextureFilter(official_logo,TEXTURE_FILTER_BILINEAR);
        SetTextureWrap(official_logo,TEXTURE_WRAP_CLAMP);
    }
    const char *glade=ArtworkPath("victory-glade.png");
    if(FileExists(glade)){
        victory_glade=LoadTexture(glade);
        if(IsTextureValid(victory_glade))SetTextureFilter(victory_glade,TEXTURE_FILTER_BILINEAR);
    }
    const char *victory_effect=ArtworkPath("victory-glade.fs");
    if(FileExists(victory_effect))victory_shader=LoadShader(NULL,victory_effect);
    if(IsShaderValid(victory_shader))victory_time_location=GetShaderLocation(victory_shader,"victorySeconds");
    const char *path=ArtworkPath("opening.fs");
    if(FileExists(path))opening_shader=LoadShader(NULL,path);
    if(IsShaderValid(opening_shader)){
        opening_time_location=GetShaderLocation(opening_shader,"sceneSeconds");
        opening_reveal_location=GetShaderLocation(opening_shader,"menuReveal");
    }
}

void UiUnloadArtwork(void)
{
    if(IsTextureValid(official_logo))UnloadTexture(official_logo);
    if(IsTextureValid(victory_glade))UnloadTexture(victory_glade);
    victory_glade=(Texture2D){0};
    if(IsShaderValid(opening_shader))UnloadShader(opening_shader);
    if(IsShaderValid(victory_shader))UnloadShader(victory_shader);
    official_logo=(Texture2D){0};
    opening_shader=(Shader){0};
    opening_time_location=opening_reveal_location=-1;
    victory_shader=(Shader){0};
    victory_time_location=-1;
}

static Color C(unsigned hex){return GetColor(hex);}

static void OpeningArtwork(float t,float reveal)
{
    DrawRectangle(0,0,MORPH_WIDTH,MORPH_HEIGHT,C(0x1d1444ff));
    if(!IsTextureValid(official_logo))return;
    float scale=fminf((float)MORPH_WIDTH/official_logo.width,(float)MORPH_HEIGHT/official_logo.height);
    float width=official_logo.width*scale,height=official_logo.height*scale;
    float x=(MORPH_WIDTH-width)*.5f,y=(MORPH_HEIGHT-height)*.5f;
    Rectangle source={0,0,official_logo.width,official_logo.height};
    if(opening_time_location>=0 && opening_reveal_location>=0){
        // UVs outside the source extend its edge colors under the moving mist.
        Rectangle extended={-x/scale,-y/scale,MORPH_WIDTH/scale,MORPH_HEIGHT/scale};
        SetShaderValue(opening_shader,opening_time_location,&t,SHADER_UNIFORM_FLOAT);
        SetShaderValue(opening_shader,opening_reveal_location,&reveal,SHADER_UNIFORM_FLOAT);
        BeginShaderMode(opening_shader);
        DrawTexturePro(official_logo,extended,(Rectangle){0,0,MORPH_WIDTH,MORPH_HEIGHT},(Vector2){0},0,WHITE);
        EndShaderMode();
        return;
    }
    if(x>0){
        DrawTexturePro(official_logo,(Rectangle){0,0,1,source.height},
            (Rectangle){0,y,x,height},(Vector2){0},0,WHITE);
        DrawTexturePro(official_logo,(Rectangle){source.width-1,0,1,source.height},
            (Rectangle){x+width,y,x,height},(Vector2){0},0,WHITE);
    }
    DrawTexturePro(official_logo,source,(Rectangle){x,y,width,height},(Vector2){0},0,WHITE);
}

static void OpeningMotes(float t)
{
    for(int i=0;i<48;i++){
        float depth=(i%3)*.5f;
        float side=i%2?1.0f:-1.0f;
        float age=fmodf(t*(.107f+depth*.085f)+i*.317f,1.0f);
        float wave=sinf(age*6.2832f+i*1.927f);
        float y=500-age*(430+depth*110);
        float x=480+side*(147+(i*83%320)+wave*(20+depth*33)+age*16);
        float alpha=sinf(age*3.14159f)*(.32f+depth*.34f);
        alpha*=.78f+.22f*sinf(t*(2.1f+depth)+i*.74f);
        float radius=1.0f+depth*(1.0f+i%3*.47f);
        Color color=C(i%8==0?0xffc38dff:i%3==0?0xf797eaff:0xb28cffff);
        DrawCircleGradient((int)x,(int)y,radius*4.4f,Fade(color,.42f*alpha),BLANK);
        DrawCircleV((Vector2){x,y},radius,Fade(color,alpha));
        if(i%9==0){
            DrawLineEx((Vector2){x,y-radius*3},(Vector2){x,y+radius*3},1,Fade(color,alpha*.6f));
            DrawLineEx((Vector2){x-radius*2.2f,y},(Vector2){x+radius*2.2f,y},1,Fade(color,alpha*.6f));
        }
    }
    for(int i=0;i<11;i++){
        // Near petals fall across the outer branches at a different speed from the motes.
        float age=fmodf(t*(.16f+(i%4)*.024f)+i*.387f,1);
        float side=i%2?1.0f:-1.0f;
        float wave=sinf(age*7.1f+i*.64f);
        float x=480+side*(225+(i*43%185)+44*wave-43*age);
        float y=9+age*(404+(i%3)*95);
        float spin=wave*37+t*(32+i*3);
        float taper=sinf(age*3.14159f);
        DrawPoly((Vector2){x,y},4,2.7f+(i%3),spin,Fade(C(0xea7fcbff),taper*.60f));
        DrawCircleV((Vector2){x-.6f,y-.8f},1,Fade(C(0xffc1e9ff),taper*.66f));
    }
}

void UiOpeningScene(float seconds,float reveal)
{
    OpeningArtwork(seconds,reveal);
    OpeningMotes(seconds);
}

void UiSpectralBackdrop(float t)
{
    DrawCircleGradient(136,248,286,Fade(C(0x965bcfff),.25f),BLANK);
    DrawCircleGradient(839,166,254,Fade(C(0x8038bfff),.30f+.04f*sinf(t*.7f)),BLANK);
    for(int i=0;i<48;i++){
        float x=fmodf(i*127.0f+t*(3+i%4),MORPH_WIDTH);
        float y=fmodf(i*67.0f+MORPH_HEIGHT-fmodf(t*(4+i%3),MORPH_HEIGHT),MORPH_HEIGHT);
        float opacity=.16f+.17f*(.5f+.5f*sinf(i+t*1.4f));
        DrawCircle((int)x,(int)y,1+(i%7==0),Fade(i%5==0?C(0xffdba8ff):C(0xd5a4ffff),opacity));
    }
}
typedef struct VictoryHero {
    int world;
    float x,y,ground,scale,phase,hop;
    bool face_left;
    unsigned light;
} VictoryHero;

static void VictoryLandscape(float t)
{
    if(IsTextureValid(victory_glade)){
        float scale=fmaxf((float)MORPH_WIDTH/victory_glade.width,(float)MORPH_HEIGHT/victory_glade.height);
        float w=MORPH_WIDTH/scale,h=MORPH_HEIGHT/scale;
        Rectangle src={(victory_glade.width-w)*.5f,(victory_glade.height-h)*.5f,w,h};
        if(victory_time_location>=0){
            SetShaderValue(victory_shader,victory_time_location,&t,SHADER_UNIFORM_FLOAT);
            BeginShaderMode(victory_shader);
        }
        DrawTexturePro(victory_glade,src,
            (Rectangle){0,0,MORPH_WIDTH,MORPH_HEIGHT},(Vector2){0},0,WHITE);
        if(victory_time_location>=0)EndShaderMode();
    }else{
        DrawRectangleGradientV(0,0,MORPH_WIDTH,MORPH_HEIGHT,C(0x675487ff),C(0x1a2d40ff));
        DrawCircleGradient(717,110,225,Fade(C(0xffdda9ff),.28f),BLANK);
        BossDrawPortrait(t,true);
    }

    float fading=expf(-t*.63f);
    DrawCircleGradient(635,268,72,Fade(C(0xaa58ffff),.13f*fading),BLANK);
    for(int i=0;i<25;i++){
        float life=fminf(1,t/(2.9f+i%9*.32f));
        float x=566+i*37%149+sinf(life*7+i)*22*life;
        float y=270-i*11%46-life*(48+i%7*13);
        float alpha=(1-life)*fading;
        DrawCircleGradient((int)x,(int)y,8+i%5,Fade(C(0xb979ffff),.32f*alpha),BLANK);
        DrawCircleV((Vector2){x,y},1+i%3*.45f,Fade(C(0xe7b6ffff),.65f*alpha));
    }
    for(int i=0;i<40;i++){
        float life=fmodf(t*(.13f+i%3*.03f)+i*.38197f,1.0f);
        float x=38+(i*109%875)+22*sinf(life*5+i);
        float y=420-life*(315+i%9*13);
        float alpha=sinf(PI*life)*(.28f+i%4*.10f);
        Color light=C(i%4==0?0x90dfedff:i%3==0?0xeeb0ddff:0xffdeb5ff);
        DrawCircleGradient((int)x,(int)y,4+i%4,Fade(light,.57f*alpha),BLANK);
        DrawCircleV((Vector2){x,y},.7f+i%3*.27f,Fade(light,alpha));
    }
}

static void VictoryCelebration(float t)
{
    /* An airborne pair circles the others, while the fish jumps near the water. */
    const VictoryHero heroes[]={
        {0,188,311,382,1.39f,.40f,13,false,0xffd28cff},
        {2,345,343,397,1.39f,1.6f,16,false,0xe6aaffff},
        {5,736,350,415,1.59f,1.15f,16,true,0xfbdca4ff},
        {1,267,385,428,1.44f,.57f,24,false,0x86d9faff},
        {3,489,402,445,1.53f,.12f,14,false,0xb0e7ffff},
        {4,611,408,435,1.66f,1.5f,13,true,0xd0e6a9ff}
    };
    for(unsigned i=0;i<sizeof(heroes)/sizeof(*heroes);i++){
        const VictoryHero *h=&heroes[i];
        float pulse=sinf(t*(2.6f+.08f*i)+h->phase);
        bool airborne=h->world==0||h->world==2||h->world==5;
        float hop=airborne?(.55f+.45f*pulse):powf(fmaxf(0,pulse),1.7f);
        float x=h->x+sinf(t*1.65f+h->phase)*(airborne?7.0f:3.0f);
        float y=h->y-hop*h->hop;
        Color light=C(h->light);
        DrawEllipse((int)(x+5),(int)h->ground,32+5*hop,6,Fade(C(0x160f29ff),airborne?.23f:.43f-.12f*hop));
        DrawCircleGradient((int)x,(int)(y-12),49,Fade(light,.14f),BLANK);
        if(h->world==1){
            float ripple=fmodf(t*.47f+.44f,1.0f);
            DrawEllipseLines((int)x,(int)h->ground,15+31*ripple,3+6*ripple,Fade(light,.65f*(1-ripple)));
        }
        PlayerDrawPortrait(h->world,(GameVec2){x,y},h->scale,t+h->phase,true,h->face_left);
        for(int j=0;j<3;j++){
            float age=fmodf(t*.38f+j*.315f+i*.141f,1);
            float a=j*2.4f+i+age*.83f;
            float side=cosf(a)*(39+age*14);
            float up=sinf(a)*21-age*22;
            DrawCircleV((Vector2){x+side,y+up},1.2f+j*.37f,Fade(light,.62f*sinf(PI*age)));
        }
    }
}

static void ForegroundBlooms(float t)
{
    for(int i=0;i<21;i++){
        float x=i<11?9+i*13:824+(i-11)*14;
        float ground=455+(i*47%31);
        float height=16+(i*23%39);
        float bend=(4+i%4)*sinf(t*(1.17f+(i%3)*.09f)+i*.72f);
        Vector2 foot={x,ground},head={x+bend+3,ground-height};
        Color stem=C(i%3==0?0x527d72ff:0x4d665dff);
        DrawLineEx(foot,head,1.35f,Fade(stem,.81f));
        float direction=i%2?1:-1;
        DrawEllipse((int)(x+bend*.5f+direction*4),(int)(ground-height*.52f),6,2.4f,Fade(stem,.84f));
        Color petal=C(i%3==0?0xf6a4d7ff:i%3==1?0xdc7eaeff:0xbc9cdbff);
        for(int j=0;j<4;j++){
            float a=(float)j*PI*.5f+bend*.047f;
            DrawCircleV((Vector2){head.x+cosf(a)*2.6f,head.y+sinf(a)*2.2f},2.25f,Fade(petal,.82f));
        }
        DrawCircleV(head,1.15f,C(0xffd7a0ff));
    }
}

void UiVictoryScene(float seconds)
{
    VictoryLandscape(seconds);
    VictoryCelebration(seconds);
    ForegroundBlooms(seconds);
}

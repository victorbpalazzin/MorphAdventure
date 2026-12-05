/* The menu uses the supplied artwork. Victory reuses gameplay portraits. */
#include "ui_internal.h"
#include "player/player.h"
#include "effects/boss_visual.h"
#include "raylib.h"
#include "rlgl.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <inttypes.h>
static Texture2D official_logo;
void UiLoadArtwork(void)
{
    const char *path=TextFormat("%sassets/ui/official-logo.png",GetApplicationDirectory());
    if(!FileExists(path))path="assets/ui/official-logo.png";
    official_logo=LoadTexture(path);
    if(IsTextureValid(official_logo))SetTextureFilter(official_logo,TEXTURE_FILTER_BILINEAR);
}
void UiUnloadArtwork(void)
{
    if(IsTextureValid(official_logo))UnloadTexture(official_logo);
    official_logo=(Texture2D){0};
}
static Color C(unsigned hex){return GetColor(hex);}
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
static void Text(const char *text,int x,int y,int size,Color color)
{DrawText(text,x,y,size,color);}
static int Paragraph(const char *text,int y,int size,Color color)
{
    char line[256]={0},word[128];size_t used=0;
    while(*text){
        while(*text==' ')text++;
        size_t n=0;while(*text && *text!=' ' && n<sizeof(word)-1)word[n++]=*text++;
        word[n]=0;if(!n)break;
        char candidate[384];snprintf(candidate,sizeof(candidate),"%s%s%s",line,used?" ":"",word);
        if(used && MeasureText(candidate,size)>320){Text(line,605,y,size,color);y+=size+6;used=0;line[0]=0;}
        if(used)line[used++]=' ';
        if(used+n<sizeof(line)){memcpy(line+used,word,n+1);used+=n;}
    }
    if(used){Text(line,605,y,size,color);y+=size+6;}return y;
}
static void Trees(float t)
{
    for(int layer=0;layer<3;layer++)for(int i=0;i<7;i++){
        float x=i*104.0f-24+layer*27,y=160+layer*34+(i%3)*30;
        Color trunk=C(layer==0?0x9fc6a7ff:layer==1?0x689d86ff:0x345e61ff);
        float width=10+layer*7;DrawLineEx((Vector2){x,485},(Vector2){x+12,y},width,trunk);
        for(int j=0;j<4;j++){
            float yy=y+j*46,side=j%2?1:-1;
            DrawLineEx((Vector2){x+9,yy+48},(Vector2){x+side*(28+j*6),yy},width*.4f,trunk);
            DrawEllipse((int)(x+side*24),(int)yy,32+layer*4,14,Fade(C(0x87b983ff),.36f));
        }
    }
    for(int i=0;i<8;i++){
        float x=fmodf(i*93+t*9,680)-70,y=190+(i%3)*66;
        DrawEllipse((int)x,(int)y,110,22,Fade(C(0xf9edbdff),.08f));
    }
}
static void Celebrate(float t)
{
    BeginScissorMode(0,0,580,540);
    DrawRectangleGradientV(0,0,580,540,C(0xaadfd5ff),C(0xf8dfafff));
    DrawCircleGradient(306,120,200,Fade(C(0xfff4bfff),.32f),BLANK);
    DrawCircle(306,120,55,C(0xfff1b5ff));
    Trees(t);
    for(int i=0;i<3;i++)DrawCircleLines(305,146,110+i*10,Fade(C(0xfff5c6ff),.3f));
    rlPushMatrix();
    rlTranslatef(300,310,0);rlRotatef(77,0,0,1);rlScalef(.68f,.68f,1);
    rlTranslatef(-750,-300,0);BossDrawPortrait(t,true);rlPopMatrix();
    DrawEllipse(275,545,395,183,C(0x628b69ff));
    DrawEllipse(258,550,355,166,C(0x8caf7aff));
    DrawEllipse(256,556,302,154,C(0xb5c78aff));
    const GameVec2 poses[]={{89,383},{233,392},{385,379},{152,447},{314,445},{470,441}};
    for(int i=0;i<6;i++){
        float bounce=fabsf(sinf(t*2.7f+i*.8f))*10;
        GameVec2 p={poses[i].x,poses[i].y-bounce};float scale=i<3?1.35f:1.52f;
        DrawEllipse((int)p.x,(int)poses[i].y+32,34,8,Fade(C(0x121b2aff),.25f));
        PlayerDrawPortrait(i,p,scale,t+i*.13f,true);
    }
    for(int i=0;i<38;i++){
        float x=fmodf(i*97.0f+t*13,550),y=fmodf(i*61.0f+540-fmodf(t*14,540),540);
        Color color=ColorFromHSV((float)(i*43%360),.45f,.95f);
        if(y<350 || x<35 || x>535){
            DrawCircle((int)x,(int)y,i%3+1,Fade(color,.65f));
            if(i%4==0){DrawLine((int)x-4,(int)y,(int)x+4,(int)y,Fade(color,.6f));DrawLine((int)x,(int)y-4,(int)x,(int)y+4,Fade(color,.6f));}
        }
    }
    for(int i=0;i<20;i++){
        float x=i*31.0f-10,y=484+(i%4)*6;
        Color leaf=C(0x426d59ff);
        DrawLineEx((Vector2){x,y+28},(Vector2){x+7,y},2,leaf);
        DrawEllipse((int)x+9,(int)y+8,8,3,leaf);
        if(i%3==0){DrawCircle((int)x+7,(int)y,4,C(0xffe7b0ff));DrawCircle((int)x+7,(int)y,1,C(0xcfa365ff));}
    }
    DrawRectangleGradientV(0,486,580,54,BLANK,Fade(C(0x214d44ff),.85f));
    EndScissorMode();
}
void UiNarrativeDraw(const UiState *s,const GameState *g)
{
    float t=s->narrative_seconds;
    if(g->mode==GAME_INTRO){
        DrawRectangleGradientV(0,0,MORPH_WIDTH,MORPH_HEIGHT,C(0x21154aff),C(0x120b24ff));
        UiSpectralBackdrop(t);
        if(IsTextureValid(official_logo)){
            float scale=fminf(580.0f/official_logo.width,488.0f/official_logo.height);
            float width=official_logo.width*scale,height=official_logo.height*scale;
            DrawTexturePro(official_logo,(Rectangle){0,0,official_logo.width,official_logo.height},
                (Rectangle){(580-width)*.5f,(540-height)*.5f,width,height},(Vector2){0},0,WHITE);
        }
        DrawRectangleRounded((Rectangle){594,53,342,484},.08f,16,C(0x231638ec));
        DrawRectangleRoundedLinesEx((Rectangle){594,53,342,484},.08f,16,1,C(0x805eb56a));
        Text(g->edu.enabled?"EDUCATIVO":"ARCADE",611,77,15,C(0xd8b6ffff));
        Text("Os mundos em perigo",611,109,26,C(0xffdeb3ff));
        DrawLine(611,152,919,152,C(0x8d65b979));
        Paragraph(g->edu.enabled?
            "Reúna letras, resolva desafios de lógica e atravesse os seis mundos para enfrentar Grootspectro.":
            "Atravesse os seis mundos, reúna suas energias e enfrente Grootspectro para restaurar o equilíbrio.",
            179,19,C(0xf0e5faff));
        Text("Espaço / cima / W: voar",611,337,17,C(0xf0e5faff));
        Text("J: megarraio   /   F11: tela cheia",611,364,16,C(0xcab4e7ff));
        return;
    }
    Celebrate(t);
    DrawRectangleGradientV(580,0,380,540,C(0x282044ff),C(0x161429ff));
    DrawLine(580,25,580,515,C(0xaa8ec377));
    Text("O EQUILÍBRIO RESTAURADO",605,42,14,C(0xdab9ffff));
    Text("Vitória!",603,78,47,C(0xffdeb3ff));
    DrawLine(605,146,925,146,C(0xaa8ec377));
    int y=Paragraph("Grootspectro caiu. Os seis mundos voltaram a florescer.",180,22,C(0xf0e5faff));
    Paragraph("Os heróis celebram juntos a natureza restaurada.",y+22,18,C(0xbcf8d9ff));
    char score[80];snprintf(score,sizeof(score),"Pontuação final  %" PRIu64,g->score);
    Text(score,605,380,20,C(0xffdeb3ff));
}

#include "ui_internal.h"
#include "core/game.h"
#include "items/items.h"
#include "raylib.h"
#include <math.h>
#include <stdio.h>
#include <inttypes.h>
static const char *names[]={"Ar","Agua","Floresta","Gelo","Terra","Fogo"};
static const Color ink={237,246,236,255},gold={244,218,158,255},mint={156,239,213,255};
static void Center(const char *text,int y,int size,Color c)
{DrawText(text,480-MeasureText(text,size)/2,y,size,c);}
static void Panel(Rectangle r,Color color)
{DrawRectangleRounded(r,.12f,12,color);DrawRectangleRoundedLinesEx(r,.12f,12,1,GetColor(0xb5d9ca55));}
static void Heart(int x,int y,bool alive)
{
    Color c=alive?GetColor(0xf39d9bff):GetColor(0x73818b88);
    DrawCircle(x-5,y-3,6,c);DrawCircle(x+5,y-3,6,c);
    DrawTriangle((Vector2){x-11,y-2},(Vector2){x,y+12},(Vector2){x+11,y-2},c);
}
static void Button(UiButton b,float highlight,float alpha)
{
    Rectangle r={b.rect.x,b.rect.y,b.rect.width,b.rect.height};
    bool primary=b.command!=COMMAND_RESTART && b.command!=COMMAND_NONE;
    Color fill=GetColor(primary?0x7049a5ff:0x291f47ff);
    fill=ColorLerp(fill,GetColor(primary?0x9164c1ff:0x4d376eff),highlight);
    DrawRectangleRounded(r,.24f,12,Fade(fill,alpha));
    DrawRectangleRoundedLinesEx(r,.24f,12,1+highlight,Fade(ColorLerp(GetColor(0x886bb0ff),gold,highlight),alpha));
    if(highlight>.02f){
        Rectangle rim={r.x-4,r.y-4,r.width+8,r.height+8};
        DrawRectangleRoundedLinesEx(rim,.24f,12,1,Fade(GetColor(0xbb95ffff),.45f*highlight*alpha));
    }
    int size=primary?22:17;
    DrawText(b.label,(int)(r.x+(r.width-MeasureText(b.label,size))/2),(int)(r.y+(r.height-size)/2),size,Fade(ink,alpha));
}
static void PresentationFade(float seconds)
{
    float progress=fminf(1,seconds/.42f);
    if(progress<1)DrawRectangle(0,0,MORPH_WIDTH,MORPH_HEIGHT,
        Fade(GetColor(0x130c22ff),(1-progress)*(1-progress)));
}
static void AudioPanel(const UiAudioView *a)
{
    static const char *labels[3]={"Geral","Musica","Efeitos"};
    UiAudioRects r=UiAudioLayout();char text[32];
    Panel((Rectangle){r.panel.x,r.panel.y,r.panel.width,r.panel.height},GetColor(0x0d2233f0));
    DrawText("SOM",210,208,18,gold);
    DrawText("Tudo congelado ate voce continuar.",262,211,14,Fade(ink,.75f));
    Rectangle m={r.mute.x,r.mute.y,r.mute.width,r.mute.height};
    Panel(m,a->muted?GetColor(0x6b2a33ff):GetColor(0x1f6b4cff));
    const char *mute=a->muted?"Mudo":"Som ligado";
    DrawText(mute,(int)(m.x+(m.width-MeasureText(mute,16))/2),(int)m.y+5,16,ink);
    for(int i=0;i<3;i++){
        float y=r.minus[i].y;bool sel=a->selected==i;
        if(sel)DrawRectangleRoundedLinesEx((Rectangle){200,y-3,560,32},.3f,8,2,Fade(gold,.8f));
        DrawText(labels[i],214,(int)y+4,18,sel?gold:ink);
        for(int k=0;k<2;k++){
            GameRect b=k?r.plus[i]:r.minus[i];
            Panel((Rectangle){b.x,b.y,b.width,b.height},GetColor(0x254251ff));
            DrawText(k?"+":"-",(int)(b.x+b.width/2-(k?5:3)),(int)b.y+3,20,ink);
        }
        Rectangle bar={r.bar[i].x,r.bar[i].y,r.bar[i].width,r.bar[i].height};
        DrawRectangleRounded(bar,.5f,8,GetColor(0x0b1d2dff));
        float v=a->muted?0:a->volume[i];
        if(v>0)DrawRectangleRounded((Rectangle){bar.x,bar.y,bar.width*v,bar.height},.5f,8,a->muted?Fade(mint,.3f):mint);
        snprintf(text,sizeof(text),"%d%%",(int)(a->volume[i]*100+.5f));
        DrawText(text,692,(int)y+5,16,a->muted?Fade(ink,.5f):ink);
    }
}
static void DrawOpeningPrompt(float alpha)
{
    const char *before="PRESSIONE ESPAÇO, W OU";
    const char *after="PARA CONTINUAR";
    const int size=18, y=504;
    int left=MeasureText(before,size),right=MeasureText(after,size);
    int x=(MORPH_WIDTH-left-right-36)/2;
    int cross=x+left+18;
    Color light=GetColor(0xffede1ff);
    for(int shadow=2;shadow>=0;shadow--){
        Color color=shadow==2?Fade(GetColor(0xa95bf1ff),.35f*alpha):
            shadow==1?Fade(GetColor(0x0d0822ff),alpha):Fade(light,alpha);
        DrawText(before,x,y+shadow,size,color);
        DrawText(after,x+left+36,y+shadow,size,color);
        DrawLineEx((Vector2){cross-5,y+4+shadow},(Vector2){cross+5,y+14+shadow},2.4f,color);
        DrawLineEx((Vector2){cross+5,y+4+shadow},(Vector2){cross-5,y+14+shadow},2.4f,color);
    }
}

static void Opening(const UiState *s)
{
    float progress=s->opening==UI_MENU?1:fminf(1,s->opening_seconds/UI_REVEAL_SECONDS);
    UiOpeningScene(s->narrative_seconds,progress*progress*(3-2*progress));
    float prompt=fmaxf(0,1-progress/.48f);
    float buttons=fmaxf(0,(progress-.50f)/.50f);
    // The prompt clears before the buttons reach their final positions.
    if(prompt>0){
        float pulse=.86f+.14f*sinf(s->narrative_seconds*2.6f);
        DrawOpeningPrompt(prompt*pulse);
    }
    if(buttons>0){
        buttons=buttons*buttons*(3-2*buttons);
        DrawRectangleGradientV(0,462,MORPH_WIDTH,78,BLANK,
            Fade(GetColor(0x10091fff),.78f*buttons));
        UiButton options[2];unsigned count=UiButtons(GAME_INTRO,options);
        for(unsigned i=0;i<count;i++){
            float active=s->button_highlight[i]*buttons;
            options[i].rect.y+=8*(1-buttons)-1.5f*active;
            GameRect r=options[i].rect;
            float sweep=fmodf(s->narrative_seconds*.52f+i*.28f,1);
            float x=r.x+16+(r.width-32)*sweep;
            if(active>.02f){
                DrawCircleGradient((int)x,(int)(r.y+2),28,Fade(GetColor(0xdb8cffff),.27f*active),BLANK);
            }
            Button(options[i],s->button_highlight[i],buttons);
            float half_width=14*sinf(sweep*3.14159f);
            if(active>.02f){
                DrawLineEx((Vector2){x-half_width,r.y+1},(Vector2){x+half_width,r.y+1},1.4f,
                    Fade(GetColor(0xffe6bbff),.58f*active*sinf(sweep*3.14159f)));
            }
        }
    }
}
static void VictoryButton(UiButton button,float active,float alpha)
{
    GameRect b=button.rect;
    Rectangle r={b.x,b.y,b.width,b.height};
    bool primary=button.command==COMMAND_RETRY;
    Color violet=GetColor(0x9e70c8ff);
    Color fill=ColorLerp(GetColor(primary?0x4d305fff:0x211a36ff),GetColor(0x724694ff),active);
    Color rim=ColorLerp(violet,gold,active);
    if(active>.02f)DrawRectangleRoundedLinesEx((Rectangle){r.x-3,r.y-3,r.width+6,r.height+6},1,18,1,Fade(violet,.5f*active*alpha));
    DrawRectangleRounded(r,1,18,Fade(fill,alpha*.94f));
    DrawRectangleRoundedLinesEx(r,1,18,1.1f,Fade(rim,(.65f+.35f*active)*alpha));
    DrawLineEx((Vector2){r.x+19,r.y+3},(Vector2){r.x+r.width-19,r.y+3},1,Fade(rim,.23f*alpha));
    int size=17;
    DrawText(button.label,(int)(r.x+(r.width-MeasureText(button.label,size))/2),
        (int)(r.y+(r.height-size)/2),size,Fade(ink,alpha));
}

static void Victory(const UiState *s,const GameState *g)
{
    float t=s->narrative_seconds;
    UiVictoryScene(t);
    float in=fminf(1,fmaxf(0,(t-.15f)/.70f));
    in=in*in*(3-2*in);
    DrawRectangleGradientV(0,392,MORPH_WIDTH,148,BLANK,Fade(GetColor(0x110e23ff),.96f));
    DrawText("GROOTSPECTRO DERROTADO",53,449,22,Fade(gold,in));
    DrawText("Os seis mundos voltaram a florescer.",55,478,15,Fade(ink,in*.95f));
    char score[64];snprintf(score,sizeof(score),"Pontuação final  %" PRIu64,g->score);
    DrawText(score,55,501,14,Fade(GetColor(0xd2b2ebff),in));
    UiButton buttons[2];unsigned count=UiButtons(GAME_WON,buttons);
    for(unsigned i=0;i<count;i++){
        buttons[i].rect.y+=5*(1-in);
        VictoryButton(buttons[i],s->button_highlight[i],in);
    }
    float veil=1-fminf(1,t/.70f);
    if(veil>0)DrawRectangle(0,0,MORPH_WIDTH,MORPH_HEIGHT,
        Fade(GetColor(0x221334ff),veil*veil));
}

void UiDraw(const UiState *s,const GameState *g,const ItemsView *v)
{
    if(g->mode==GAME_INTRO){
        Opening(s);
        PresentationFade(s->narrative_seconds);
        return;
    }
    if(g->mode==GAME_WON){
        Victory(s,g);
        return;
    }
    if(g->mode==GAME_LOST){
        DrawRectangle(0,0,MORPH_WIDTH,MORPH_HEIGHT,GetColor(0x10091de8));
        UiSpectralBackdrop(s->narrative_seconds);
        Panel((Rectangle){204,89,552,396},GetColor(0x201331f5));
        DrawLine(264,133,696,133,Fade(GetColor(0xc49befff),.42f));
        Center("A sombra prevaleceu",163,33,gold);
        Center("Uma nova partida começa no Ar, com três vidas.",226,18,ink);
        char score[96];snprintf(score,sizeof(score),"Pontuação final  %" PRIu64,g->score);
        Center(score,281,22,GetColor(0xdab9ffff));
        UiButton buttons[2];unsigned count=UiButtons(g->mode,buttons);
        for(unsigned i=0;i<count;i++)Button(buttons[i],s->button_highlight[i],1);
        PresentationFade(s->narrative_seconds);
        return;
    }
    char text[160];int world=g->world>=0 && g->world<6?g->world:0;
    Panel((Rectangle){18,12,852,68},GetColor(0x10283de6));
    snprintf(text,sizeof(text),"%02d / 06  %s",world+1,names[world]);DrawText(text,32,20,18,gold);
    for(int i=0;i<(g->lives>3?g->lives:3) && i<6;i++)Heart(40+i*25,57,i<g->lives);
    snprintf(text,sizeof(text),"PONTOS  %" PRIu64,g->score);
    DrawText(text,195,24,s->score_pulse>0?22:20,s->score_pulse>0?gold:ink);
    float progress=g->minimum_distance>0?fminf(1,fmaxf(0,g->distance/g->minimum_distance)):0;
    snprintf(text,sizeof(text),"Percurso %d%%",(int)floorf(progress*100));DrawText(text,195,52,16,mint);
    bool combat=g->boss.stage!=BOSS_DORMANT;
    unsigned collected=combat?g->boss.energy.collected:v->collected;
    unsigned required=combat?g->boss.energy.required:GameEnergyRequired(g->world);bool full=required>0 && collected>=required;
    float fraction=combat?(required?(float)collected/required:0):GameEnergyFraction(v->collected,g->world);
    UiProgressLabel(g,collected,required,full?100:(int)floorf(fraction*100),text,sizeof(text));
    DrawText(text,563,20,18,full?mint:ink);
    Rectangle battery={565,47,275,22};
    if(full)DrawRectangleRounded((Rectangle){560,42,285,32},.4f,12,Fade(mint,.12f+.12f*fabsf(sinf(s->charge_pulse*.25f))));
    DrawRectangleRoundedLinesEx(battery,.2f,8,2,ink);DrawRectangle(841,53,6,10,ink);
    float width=267*fminf(fraction,fmaxf(0,combat?g->boss.battery_display:s->battery));
    if(width>0)DrawRectangleGradientH(569,51,(int)width,14,GetColor(0x52cbb3ff),GetColor(0xd7ff8aff));
    if(combat){
        for(int i=0;i<7;i++){
            float segment=267.0f/7,amount=fminf(segment,fmaxf(0,width-i*segment));
            if(amount>0)DrawRectangle((int)(569+i*segment),51,(int)amount,14,ColorFromHSV(i*48,.7f,1));
        }
        Panel((Rectangle){300,87,560,65},GetColor(0x170e2aee));
        DrawText("GROOTSPECTRO",316,95,20,GetColor(0xe2bdffff));
        snprintf(text,sizeof(text),"FASE %u / 3",g->boss.phase);DrawText(text,723,98,16,ink);
        for(unsigned i=0;i<3;i++)DrawRectangleRounded((Rectangle){316+i*176.0f,123,166,16},.3f,8,i<g->boss.segments?GetColor(0xad63e6ff):GetColor(0x35263fff));
        if(g->mode==GAME_BOSS){
            Panel((Rectangle){235,492,490,33},GetColor(0x10283de6));
            bool pad=UiGamepadHints();
            const char *hint=g->boss.stage==BOSS_DYING?"O equilíbrio está sendo restaurado...":
                g->boss.beam_active?"MEGARRAIO EM AÇÃO!":full?(pad?"MEGARRAIO PRONTO!  Aperte Quadrado":"MEGARRAIO PRONTO!  Aperte J"):
                pad?"Colete energia multicolorida  |  Quadrado dispara o megarraio":"Colete energia multicolorida  |  J dispara o megarraio";
            Center(hint,501,16,full?gold:ink);
        }
    }
    for(unsigned i=0;i<v->boost_count && i<MORPH_MAX_BOOSTS;i++){
        const ItemBoostDefinition *d=ItemsBoostDefinition(v->boosts[i].type);if(!d)continue;
        if(v->boosts[i].seconds_left<0)snprintf(text,sizeof(text),"%s | 1 impacto",d->name);
        else snprintf(text,sizeof(text),"%s | %ds",d->name,(int)ceilf(v->boosts[i].seconds_left));
        float bx=combat?18:18+i*206.0f,by=combat?87+i*36.0f:87;
        Panel((Rectangle){bx,by,198,32},GetColor(0x10283dd9));DrawText(text,(int)bx+10,(int)by+8,16,GetColor(d->color));
    }
    if(s->title_steps>0 && (g->mode==GAME_PLAY || g->mode==GAME_PORTAL)){
        float alpha=fminf(1,fminf(s->title_steps/35,(185-s->title_steps)/20));
        DrawRectangleRounded((Rectangle){350,119,260,70},.25f,12,Fade(GetColor(0x10283dff),alpha*.55f));
        snprintf(text,sizeof(text),"MUNDO %02d",world+1);Center(text,127,16,Fade(gold,alpha));Center(names[world],150,30,Fade(ink,alpha));
    }
    if(g->edu.enabled && g->edu.grace_steps>0 && (g->mode==GAME_PLAY || g->mode==GAME_BOSS)){
        snprintf(text,sizeof(text),"PROTEGIDO  %ds",(int)ceilf(g->edu.grace_steps/60));
        Panel((Rectangle){18,492,200,32},GetColor(0x10283de6));DrawText(text,32,499,18,mint);
    }
    bool modal=g->mode==GAME_PAUSED;
    if(modal){
        DrawRectangle(0,0,960,540,GetColor(0x071322a6));Panel((Rectangle){150,98,660,382},GetColor(0x132c3ff5));
        DrawLineEx((Vector2){240,125},(Vector2){720,125},2,Fade(gold,.6f));
        Center("A aventura espera",150,30,gold);
        if(g->mode==GAME_PAUSED){
            UiAudioView a=UiGetAudioView();
            if(a.available)AudioPanel(&a);
            else{
                Center("Tudo fica congelado ate voce continuar.",230,20,ink);
                Center(UiGamepadHints()?"OPTIONS ou Circulo continua. X ativa o botao em foco.":"P continua. Espaco ativa o botao em foco.",274,20,mint);
            }
        }
    }
    UiButton b[2];unsigned n=UiButtons(g->mode,b);
    for(unsigned i=0;i<n;i++)Button(b[i],s->focus==(int)i && modal,1);
    if(modal)Center(UiGamepadHints()?(g->mode==GAME_PAUSED && UiGetAudioView().available?
        "X confirma  |  Circulo volta  |  L1/R1 canal  |  <- -> volume  |  Triangulo: mudo":
        "Direcional escolhe  |  X confirma  |  Circulo volta  |  OPTIONS pausa"):
        g->mode==GAME_PAUSED && UiGetAudioView().available?"Espaco ativa  |  P continua  |  1-3 e setas: volume  |  M: mudo":
        "Espaco ativa a opcao em foco  |  P pausa durante a partida",497,16,ink);
    if(UiGetAudioView().muted && (g->mode==GAME_PLAY||g->mode==GAME_PORTAL||g->mode==GAME_TRANSITION||g->mode==GAME_BOSS))
        DrawText("MUDO (M)",884,74,14,Fade(gold,.85f));
    if(g->mode==GAME_QUIZ)UiQuizDraw(s,g);
}

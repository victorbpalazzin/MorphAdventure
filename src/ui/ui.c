#include "ui_internal.h"
#include "core/game.h"
#include <math.h>
#include <string.h>
static UiState state;
static bool fullscreen, fullscreen_request;
void UiSetFullscreen(bool enabled){fullscreen=enabled;}
bool UiTakeFullscreenRequest(void)
{
    bool requested=fullscreen_request;
    fullscreen_request=false;
    return requested;
}
static bool Init(void *p){memset(p,0,sizeof(UiState));return true;}
static void Shutdown(void *p){memset(p,0,sizeof(UiState));}
static void Reset(void *p,const GameState *g,const WorldConfig *c)
{(void)c;UiState *s=p;memset(s,0,sizeof(*s));s->score=g->score;s->title_steps=185;s->input_mode=g->mode;s->hover=-1;s->opening=g->run_id>1?UI_MENU:UI_SPLASH;}
unsigned UiButtons(GameMode mode,UiButton b[2])
{
    if(mode==GAME_INTRO){
        b[0]=(UiButton){{236,496,236,32},COMMAND_START,"Iniciar Jogo"};
        b[1]=(UiButton){{488,496,236,32},COMMAND_NONE,
            fullscreen?"Tela cheia: ligada":"Tela cheia: desligada"};
        return 2;
    }
    if(mode==GAME_WON){
        b[0]=(UiButton){{605,430,320,46},COMMAND_RETRY,"Jogar Novamente"};
        b[1]=(UiButton){{605,485,320,36},COMMAND_RESTART,"Menu Principal"};
        return 2;
    }
    if(mode==GAME_PLAY || mode==GAME_PORTAL || mode==GAME_TRANSITION || mode==GAME_BOSS){b[0]=(UiButton){{888,18,54,52},COMMAND_TOGGLE_PAUSE,"II"};return 1;}
    if(mode!=GAME_PAUSED && mode!=GAME_LOST)return 0;
    b[0]=(UiButton){{300,354,360,52},mode==GAME_PAUSED?COMMAND_RESUME:COMMAND_RETRY,
        mode==GAME_PAUSED?"Continuar":"Tentar novamente"};
    b[1]=(UiButton){{300,419,360,40},COMMAND_RESTART,"Voltar ao inicio"};return 2;
}
static bool Inside(GameVec2 p,GameRect r)
{return p.x>=r.x && p.y>=r.y && p.x<r.x+r.width && p.y<r.y+r.height;}
static UiAudioView audio_view;
static UiAudioRequest audio_request={-1,0,false};
UiAudioRects UiAudioLayout(void)
{
    UiAudioRects r;memset(&r,0,sizeof(r));
    r.panel=(GameRect){190,198,580,138};r.mute=(GameRect){646,206,112,24};
    for(int i=0;i<3;i++){
        float y=238+i*31.0f;
        r.minus[i]=(GameRect){352,y,30,26};r.bar[i]=(GameRect){392,y+8,250,10};r.plus[i]=(GameRect){652,y,30,26};
    }
    return r;
}
void UiSetAudioView(UiAudioView view){audio_view=view;}
UiAudioView UiGetAudioView(void){return audio_view;}
UiAudioRequest UiTakeAudioRequest(void){UiAudioRequest r=audio_request;audio_request=(UiAudioRequest){-1,0,false};return r;}
static bool AudioClick(GameVec2 p)
{
    if(!audio_view.available)return false;
    UiAudioRects r=UiAudioLayout();
    if(Inside(p,r.mute)){audio_request.toggle_mute=true;return true;}
    for(int i=0;i<3;i++){
        if(Inside(p,r.minus[i])){audio_request.channel=i;audio_request.delta=-1;return true;}
        if(Inside(p,r.plus[i])){audio_request.channel=i;audio_request.delta=1;return true;}
    }
    return false;
}
static UiDecision Input(void *p,const GameState *g,const GameInput *in)
{
    UiState *s=p;UiDecision result={0};UiButton buttons[2];unsigned n=UiButtons(g->mode,buttons);
    if(s->input_mode!=g->mode){s->input_mode=g->mode;s->focus=0;s->hover=-1;}
    int nav=s->navigation;bool activate=s->activate;s->navigation=0;s->activate=false;
    s->hover=-1;
    if(!in->focused || !n)return result;
    if(g->mode==GAME_INTRO && s->opening!=UI_MENU){
        if(s->opening==UI_SPLASH && activate){
            s->opening=UI_REVEAL;
            s->opening_seconds=0;
            s->focus=0;
        }
        result.consumes_pointer=true;
        return result;
    }
    if(in->pointer_inside)for(unsigned i=0;i<n;i++)
        if(Inside(in->pointer,buttons[i].rect))s->hover=(int)i;
    if(nav)s->focus=(s->focus+(nav>0?1:(int)n-1))%(int)n;
    if(s->focus<0 || s->focus>=(int)n)s->focus=0;
    bool modal=g->mode==GAME_INTRO||g->mode==GAME_PAUSED||g->mode==GAME_LOST||g->mode==GAME_WON;
    if(in->pointer_pressed && in->pointer_inside){
        result.consumes_pointer=modal;
        if(g->mode==GAME_PAUSED && AudioClick(in->pointer)){result.consumes_pointer=true;return result;}
        for(unsigned i=0;i<n;i++)if(Inside(in->pointer,buttons[i].rect)){
            s->focus=(int)i;result.command=buttons[i].command;
            if(result.command==COMMAND_NONE)fullscreen_request=true;
            result.consumes_pointer=true;return result;
        }
    }
    if(activate || (modal && in->impulse_pressed)){
        result.command=buttons[s->focus].command;
        if(result.command==COMMAND_NONE)fullscreen_request=true;
    }
    return result;
}
static void Step(void *p,const GameState *g,const FrameContext *f,const ItemsView *v)
{
    UiState *s=p;
    if(g->mode==GAME_INTRO || g->mode==GAME_WON || g->mode==GAME_LOST){
        if(s->narrative_mode!=g->mode){s->narrative_seconds=0;s->narrative_mode=g->mode;memset(s->button_highlight,0,sizeof(s->button_highlight));}
        if(isfinite(f->ui_seconds) && f->ui_seconds>0){
            float dt=fminf(f->ui_seconds,.1f);
            s->narrative_seconds+=dt;
            if(g->mode==GAME_INTRO && s->opening==UI_REVEAL){
                s->opening_seconds+=dt;
                if(s->opening_seconds>=UI_REVEAL_SECONDS)s->opening=UI_MENU;
            }
            for(int i=0;i<2;i++){
                float target=s->focus==i || s->hover==i ? 1 : 0;
                s->button_highlight[i]+=(target-s->button_highlight[i])*(1-expf(-dt*14));
            }
        }
        return;
    }
    if(g->mode!=GAME_PLAY && g->mode!=GAME_PORTAL && g->mode!=GAME_TRANSITION && g->mode!=GAME_BOSS)return;
    float dt=f->ui_seconds*60;if(!isfinite(dt)||dt<=0)return;
    s->score_pulse=fmaxf(0,s->score_pulse-dt);s->charge_pulse=fmaxf(0,s->charge_pulse-dt);
    if(g->score!=s->score){s->score=g->score;s->score_pulse=17;}
    unsigned required=GameEnergyRequired(g->world);
    if(v->collected==required && s->collected<required)s->charge_pulse=35;
    s->collected=v->collected;float target=GameEnergyFraction(v->collected,g->world);
    s->battery+=(target-s->battery)*(1-expf(-dt/10));
    if(fabsf(target-s->battery)<.0001f)s->battery=target;
    if(g->mode!=GAME_TRANSITION)s->title_steps=fmaxf(0,s->title_steps-dt);
}
static void Draw(void *p,const GameState *g,const ItemsView *v){UiDraw(p,g,v);}
UiApi UiModuleCreate(void){return (UiApi){{&state,Init,Reset,Shutdown},Input,Step,Draw};}
void UiQueueNavigation(int direction,bool activate){if(direction)state.navigation=direction;state.activate=state.activate||activate;}
UiSnapshot UiInspect(void){return (UiSnapshot){state.battery,state.title_steps,state.score_pulse,state.charge_pulse,state.focus,state.collected};}

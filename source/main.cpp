#include "edition.hpp"
#include <3ds.h>
#include <citro2d.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <algorithm>
#include <sys/stat.h>
#include "chess.hpp"
#include "bot.hpp"
#include "art.hpp"
#include "atlas.hpp"
#include "premium.hpp"
using namespace art;
#include "app.hpp"
#include "tactics_input.hpp"
#include "lichess/input.hpp"
#include "services_input.hpp"
#include "ui/icons.hpp"
void tableTop(const App&);
void fitText(int,int,int,float,int,const std::string&,bool center=false);
static C2D_TextBuf tb;
std::string shortLabel(const std::string&,size_t);
void txt(float x,float y,float scale,int color,const std::string& str){
    C2D_Text t;C2D_TextParse(&t,tb,str.c_str());C2D_TextOptimize(&t);
    C2D_DrawText(&t,C2D_WithColor,x,y,0,scale,scale,rgb(color));
}
#include "ui/review.hpp"
void logo(float x,float y,float s){
    round(x,y,s,s,4,green);
    // Original four-square knight mark
    rect(x+s*.23f,y+s*.23f,s*.22f,s*.22f,bg);
    rect(x+s*.55f,y+s*.55f,s*.22f,s*.22f,bg);
    rect(x+s*.55f,y+s*.23f,s*.22f,s*.22f,bg);
}
void frame(float x,float y,float size,int color,float thickness=2){
    rect(x,y,size,thickness,color);
    rect(x,y+size-thickness,size,thickness,color);
    rect(x,y+thickness,thickness,size-2*thickness,color);
    rect(x+size-thickness,y+thickness,thickness,size-2*thickness,color);
}
void squareHint(float x,float y,float size,bool occupied){
    if(occupied){
        frame(x+1,y+1,size-2,hintBorder,3);
        frame(x+2,y+2,size-4,green,1);
        return;
    }
    circle(x+size/2,y+size/2,4,hintBorder);
    circle(x+size/2,y+size/2,2,green);
}
std::string timeText(uint64_t ms){
    unsigned sec=(ms+999)/1000;char buf[20];
    snprintf(buf,sizeof(buf),"%u:%02u",sec/60,sec%60);return buf;
}
std::string clockText(uint64_t ms){
    if(ms>=10000)return timeText(ms);
    auto tenths=unsigned((ms+99)/100);
    char text[16];
    snprintf(text,sizeof(text),"0:%02u.%u",tenths/10,tenths%10);
    return text;
}
void movingPiece(const App& a,int bx,int by,int z){
    float t=a.animation();if(t>=1||!a.animationPiece)return;
    t=t*t*(3-2*t);
    int f=a.flipped?63-a.animationMove.from:a.animationMove.from;
    int d=a.flipped?63-a.animationMove.to:a.animationMove.to;
    float x=bx+((f%8)*(1-t)+(d%8)*t)*z;
    float y=by+((f/8)*(1-t)+(d/8)*t)*z;
    piece(x+1,y+1,z-2,a.animationPiece);
}
void trainingTop(const App& app);
void reviewMarker(const App& app,int boardX,int boardY,int size);
void tacticsTop(const App& a);
namespace liui {void top(const App&);}
inline void serviceTop(const App& a);
void topScreen(const App& a){
    if(a.page==services::page){serviceTop(a);return;}
    if(a.page==lichess::Session::page){liui::top(a);return;}
    if(a.page==App::Table){tableTop(a);return;}
    if(a.page>=tactics::Options||(a.page==0&&a.nav==hub::Puzzles)){tacticsTop(a);return;}
    if(a.trainer.boardVisible(a.page)){trainingTop(a);return;}
    rect(0,0,400,240,bg);
    const auto& g=a.boardGame();const auto& p=a.displayPosition();
    int bx=ui::topX,by=ui::topY,z=ui::topSize;
    round(bx-3,by-3,z*8+6,z*8+6,4,edge);
    const auto& legal=a.targets;
    const bool checked=a.boardCacheCheck(p);
    const bool animating=a.animation()<1;
    const u64 age=a.animationStart?osGetTime()-a.animationStart:0;
    const bool reviewing=a.page==training::Analysis;
    for(int y=0;y<8;y++)for(int x=0;x<8;x++){
        int sq=a.screenSquare(x,y),c=((x+y)&1)?(a.theme?teal:dark):light;
        if(sq==p.last.from)c=pastTile;
        if(sq==p.last.to)c=lastTile;
        bool kingInCheck=checked&&p.board[sq]==p.side*chess::King;
        if(kingInCheck)c=checkTile;
        if(!reviewing&&sq==a.selected&&!a.detailBoard())c=selection;
        int xx=bx+x*z,yy=by+y*z;
        rect(xx,yy,z,z,c);
        if(a.page==1&&!a.replaying&&(a.premove.from==sq||a.premove.to==sq))frame(xx+1,yy+1,z-2,0x569ce8,3);
        if(p.board[sq]&&(reviewing||!animating||sq!=a.animationMove.to))piece(xx+1,yy+1,z-2,p.board[sq]);
        if(a.page==1&&!a.replaying&&a.hints&&a.selected>=0&&std::any_of(legal.begin(),legal.end(),[&](chess::Move m){return m.to==sq;})){
            squareHint(xx,yy,z,p.board[sq]!=0);
        }
        if(!reviewing&&sq==a.selected&&!a.detailBoard())frame(xx,yy,z,green);
        else if(a.page==1&&!a.replaying&&sq==a.focus)frame(xx,yy,z,green,1);
        else if(a.page==1&&a.animations&&a.animationStart&&sq==a.animationMove.to){
            if(age>=moveMs&&age<480)frame(xx,yy,z,age<320?green:0x9cad57,1);
        }
        if(kingInCheck)frame(xx+1,yy+1,z-2,checkOutline,2);
        if(a.coords&&y==7)txt(xx+2,yy+18,.38f,((x+y)&1)?light:rankInk,std::string(1,char('a'+(sq%8))));
        if(a.coords&&x==0)txt(xx+2,yy+1,.38f,((x+y)&1)?light:rankInk,std::string(1,char('8'-sq/8)));
    }
    if(reviewing)reviewMarker(a,bx,by,z);
    else movingPiece(a,bx,by,z);
    logo(7,8,21);fitText(32,8,47,.48f,white,"Chess");
    fitText(32,23,47,.42f,green,"3DS");
    bool archive=a.detailBoard()||(a.replaying&&!a.reviewLive);
    bool match=a.playing&&!a.replaying&&!a.detailBoard();
    for(int i=0;i<2;i++){
        int y=i?144:46,side=(i?1:-1)*(a.flipped?-1:1);
        bool active=match&&a.result.empty()&&p.side==side;
        round(4,y,75,88,6,active?activePanel:panel);
        circle(16,y+14,6,side==1?light:ink);
        fitText(26,y+5,50,.44f,active?green:muted,side==1?"White":"Black");
        const auto& m=a.chosen.meta;
        std::string name=archive?(side==1?m.white:m.black):side==a.humanSide?a.player.name:engine::profiles[a.gameLevel].name;
        fitText(8,y+24,67,.47f,white,shortLabel(name,11),true);
        if(active)round(8,y+42,67,23,4,primaryActive);
        if(match&&a.timed()){
            auto ms=a.clock.remaining[side==1?0:1];
            fitText(9,y+42,65,.58f,ms<=10000?lowTime:ms<=30000?warning:white,clockText(ms),true);
        }else fitText(9,y+44,65,.44f,white,archive?"Replay":side==a.humanSide?"Local":engine::profiles[a.gameLevel].rank,true);
        fitText(8,y+66,67,.42f,active?green:muted,active?(a.timed()&&!a.clockRunning()?"Paused":checked?"Check":side!=a.humanSide&&a.bot.busy()?"Thinking":"To move"):match?(a.result.empty()?"Waiting":"Finished"):"",true);
    }
    ui::icon(ui::Wifi,325,12,16);
    fitText(345,12,52,.42f,muted,(!match&&a.li.enabled&&a.li.connected())?"Lichess":"Offline");
    txt(325,49,.43f,muted,"Last move");
    std::string last=a.detailBoard()?(p.last.from>=0?chess::square(p.last.from)+"-"+chess::square(p.last.to):"-"):
        (g.cursor?g.moves[g.cursor-1]:"-");
    fitText(325,65,70,.61f,white,last);
    rect(325,94,66,1,edge);txt(325,102,.43f,muted,"Move no.");
    int moveNo=a.detailBoard()?(a.chosen.moves.empty()?0:a.detailFull+
        int((a.chosen.moves.size()-1+(a.detailFirstSide==-1?1:0))/2)):
        (g.cursor?g.moveNumber(g.cursor-1):0);
    txt(325,118,.57f,white,std::to_string(moveNo));
    if(reviewing&&a.liReplay&&!a.li.restricted()){
        for(const auto& h:a.li.history){
            if(lichess::localId(h.id)!=a.chosen.meta.id||h.analysis.size()!=g.moves.size()||h.analysis.empty())continue;
            fitText(325,144,70,.41f,green,"Lichess");
            rect(326,161,67,34,panel);
            rect(326,178,67,1,muted);
            for(int x=0;x<67;x++){
                const auto& node=h.analysis[x*h.analysis.size()/67];
                if(!node.valid)continue;
                int height=std::clamp((training::reviewValue(node.score)-500)*17/500,-16,16);
                if(height)rect(326+x,178-std::max(0,height),1,std::abs(height),height>0?light:ink);
            }
            if(g.cursor){
                auto& node=h.analysis[g.cursor-1];
                rect(326+(g.cursor-1)*67/h.analysis.size(),161,1,34,green);
                if(node.valid)fitText(325,198,70,.42f,white,training::Analyzer::scoreText(node.score));
                fitText(325,215,70,.4f,warning,node.verdict);
            }
            return;
        }
    }
    rect(325,145,66,1,edge);
    fitText(325,154,70,.48f,green,a.detailBoard()?"Details":a.replaying?"Replay":!a.result.empty()?a.result:match?"Computer":"Ready");
    if(match&&!a.result.empty()){
        fitText(325,183,70,.46f,warning,a.timedOut?"Time":checked?"Checkmate":"Game over");
        fitText(325,202,70,.42f,muted,"START  Menu");
    }else if(match){
        txt(325,183,.42f,muted,"Level");
        fitText(325,201,70,.46f,white,engine::profiles[a.gameLevel].rank);
    }else if(!archive&&a.li.enabled&&a.li.connected()){
        fitText(325,180,69,.4f,muted,"Lichess");fitText(325,196,69,.45f,white,a.li.me.name);fitText(325,212,69,.41f,green,"Rapid "+a.li.me.rating[0]);









    }
}
#include "ui/services.hpp"
#include "menus.hpp"
struct AppLifecycle {
    App& app;
    unsigned reasons=0;
    bool refresh=true;
    static void event(APT_HookType event,void* context){
        auto& self=*static_cast<AppLifecycle*>(context);
        if(event==APTHOOK_ONSUSPEND)self.reasons|=1;
        if(event==APTHOOK_ONSLEEP)self.reasons|=2;
        if(event==APTHOOK_ONRESTORE)self.reasons&=~1u;
        if(event==APTHOOK_ONWAKEUP)self.reasons&=~2u;
        self.refresh=true;
        self.app.systemPause(self.reasons!=0);
    }
};
inline void drawTouch(const App& app){
    bottomScreen(app);
    if(app.drag.dragging){
        const auto& d=app.drag;
        if(d.target>=0){
            int v=d.rotated?63-d.target:d.target;
            frame(ui::board.x+v%8*30,v/8*30,30,green,2);
        }
        piece(std::clamp(d.x-16,0,288),std::clamp(d.y-18,0,208),32,d.sprite);
    }
}
#ifndef CHESS_QA
int main(){
    romfsInit();
    gfxInitDefault();C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);C2D_Prepare();
    bool resources=art::initPieces(atlasData,sizeof(atlasData));
    resources=ui::loadIcons()&&resources;
    resources=ui::loadReviewIcons()&&resources;
    auto top=C2D_CreateScreenTarget(GFX_TOP,GFX_LEFT);
    auto bot=C2D_CreateScreenTarget(GFX_BOTTOM,GFX_LEFT);
    tb=C2D_TextBufNew(8192);
    auto storage=std::make_unique<App>();
    App& app=*storage;app.bot.seed((uint32_t)(svcGetSystemTick()^osGetTime()));app.load();app.audio.init();app.firstSetup();
    if(!resources){app.notice="Graphics missing. Restart Chess3DS.";app.go(26);}
    AppLifecycle lifecycle{app};
    aptHookCookie hook{};
    aptHook(&hook,AppLifecycle::event,&lifecycle);
    int lastPage=0;u64 transition=0,lastDraw=0;
    while(aptMainLoop()){
        hidScanInput();u32 down=hidKeysDown(),held=hidKeysHeld();
        static int frames=0; if(held)frames++;else frames=0;
        u32 repeat=(frames>18&&frames%5==0)?held:0;
        touchPosition t{};if(held&KEY_TOUCH)hidTouchRead(&t);
        app.clockTick();
        if(app.page==App::Table){
            auto mode=app.table.mode;
            app.tickTable();
            if(app.table.mode!=mode){down=0;repeat=0;}
        }
        int oldPage=app.page,oldNav=app.nav,oldMenu=app.menu;
        auto oldPly=app.game.cursor;
        auto trainingCursor=app.trainer.lesson.cursor;
        // Apply queued server events before interpreting taps on the live board.
        const bool live=app.li.active();
        auto priorScreen=app.li.screen;
        if(live)app.onlineStep();
        if(!live||(app.page==oldPage&&app.li.screen==priorScreen))
            app.input(down,repeat,t,(held&KEY_TOUCH)!=0);
        app.web.update(app);
        if(!live)app.onlineStep();
        if(!app.li.restricted()){
        app.trainingStep();
        app.updateBot();
        app.updateReplay();
        app.trainer.tick(app.page);
        app.trainer.launchQueuedReview(app.page,app.replay);
        app.importStep();
        }
        if((oldPage==training::Board||oldPage==training::Promotion)&&app.page==training::Board&&
           app.trainer.lesson.cursor==trainingCursor+1){
            const auto& lesson=app.trainer.lesson;
            app.audio.play(audio::moveSound(lesson.positions[trainingCursor],lesson.current()));
        }
        if(!app.li.active()&&app.page!=lichess::Session::page&&oldPly==app.game.cursor&&((oldPage!=10&&app.page!=oldPage&&app.page!=1&&app.page!=10&&app.page!=App::Table&&
            app.page!=training::Promotion&&app.page!=training::Board)||
           (app.page==0&&(app.nav!=oldNav||app.menu!=oldMenu))))
            app.audio.play(audio::Effect::Menu);
        if(app.audioDirty&&osGetTime()>=app.audioSaveAt)app.flushAudioSettings();
        app.audio.update();
        if(app.page!=lastPage){lastPage=app.page;transition=osGetTime();}
        // Keep polling input, clocks, saves and workers every VBlank. Both
        // screens are static on an idle hub. Refresh once a second as a guard.
        const u64 now=osGetTime();
        const bool changed=oldPage!=app.page||oldNav!=app.nav||oldMenu!=app.menu;
        if(app.nav!=hub::Puzzles&&!app.page&&!changed&&!down&&!held&&!lifecycle.refresh&&!app.pendingSave&&
           !app.audioDirty&&!app.web.client.busy()&&now>=lastDraw&&now-lastDraw<1000&&
           (!app.animations||!transition||now-transition>fadeMs+34)){
            gspWaitForVBlank();
            continue;
        }
        lifecycle.refresh=false;
        lastDraw=now;
        C2D_TextBufClear(tb);
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(top,rgb(bg));C2D_SceneBegin(top);topScreen(app);
        C2D_TargetClear(bot,rgb(bg));C2D_SceneBegin(bot);drawTouch(app);
        if(app.animations&&transition){
            u64 elapsed=osGetTime()-transition;
            if(elapsed<fadeMs)C2D_DrawRectSolid(0,0,0,320,240,C2D_Color32(0,0,0,(u8)(40*(fadeMs-elapsed)/fadeMs)));
        }
        C3D_FrameEnd(0);
    }
    aptUnhook(&hook);
    app.systemPause(true);
    app.audio.close();
    if(ui::reviewSheet)C2D_SpriteSheetFree(ui::reviewSheet);
    if(ui::sheet)C2D_SpriteSheetFree(ui::sheet);
    if(art::pieceSheet)C2D_SpriteSheetFree(art::pieceSheet);
    storage.reset();C2D_TextBufDelete(tb);C2D_Fini();C3D_Fini();romfsExit();gfxExit();return 0;
}
#endif


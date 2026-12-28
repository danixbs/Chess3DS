#include "edition.hpp"
#include "english.hpp"
#pragma once
#include "app.hpp"

namespace tactics {
inline bool rootPage(const App& a){return !a.page&&a.nav==hub::Puzzles;}
inline bool active(const App& a){return rootPage(a)||a.page>=Options;}
inline bool showing(int p){return p==PlayBoard||p==ChoosePiece;}
inline ui::Box homeTile(int i){
    return i?ui::Box{8,77+(i-1)*30,304,28}:ui::Box{8,29,304,46};
}
inline ui::Box rowBox(int i){return {9,36+i*35,302,32};}
inline ui::Box control(int i){return {i<3?1:281,3+(i%3)*79,38,74};}
inline int number(int page){return page==Options?5:page==Days?3:page==Themes?4:page==Results?1:2;}
inline bool pollPage(const App& a){return rootPage(a)||a.page==Days;}
inline void schedule(App& a,uint64_t now,bool manual=false){
    auto& d=a.daily;
    if(!a.li.busy()&&!a.svc.busy()&&!online::lichessPaused()&&!a.web.client.busy()&&d.due(now,manual)){
        d.begin(now);
        if(!a.web.client.start(online::Request::Daily,"")){d.pending=false;d.offline=true;}
    }
}
}
inline void App::trainingStep(){
    using namespace tactics;
    if(!active(*this))return;
    auto& p=practice;uint64_t now=osGetTime();
    if(!p.loaded){
        ensureDir();p.init("romfs:/puzzles.bin",C3_ROOT "/");
        p.stats.seed^=unsigned(now);if(!p.stats.seed)p.stats.seed=1234;
        daily.restore(C3_ROOT "/");
    }
    p.day=DailyCache::date(now);
    if(pollPage(*this))schedule(*this,now);
    if(showing(page)){
        p.tick(now);
        if(p.expired(now)){p.replyAt=p.advanceAt=0;p.selected=-1;go(Summary);}
        else if(p.advanceAt&&now>=p.advanceAt){
            p.advanceAt=0;
            if(!p.load(Sprint,daily.task,now,true))go(Summary);
        }
    }
}
inline void App::practiceInput(u32 down,u32 keys,touchPosition t){
    using namespace tactics;
    auto& p=practice;
    int beforeTick=page;trainingStep();
    if(page!=beforeTick)return;
    const auto now=osGetTime();
    const bool tap=down&KEY_TOUCH,ok=down&KEY_A,back=down&KEY_B;
    auto hit=[&](ui::Box b){return tap&&b.contains(t.px,t.py);};
    auto enter=[&](int dest){p.menu=0;p.notice.clear();go(dest);};
    auto exitHub=[&](int i){openHub(hub::Puzzles);menu=i;p.notice.clear();};
    auto start=[&](Mode which,bool next=false){
        if(p.load(which,daily.task,now,next)){
            if(which==Official){p.taskDay=DailyCache::date(daily.checkedAt);}
            go(PlayBoard);
        }
    };
    auto option=[&](int& i,int n){
        if(keys&KEY_UP)i=(i+n-1)%n;
        if(keys&KEY_DOWN)i=(i+1)%n;
    };
    if(rootPage(*this)){
        if(down&KEY_START){if(playing&&result.empty())go(1);else openHub(0);return;}
        if(back){openHub(0);return;}
        if(down&(KEY_L|KEY_R|KEY_LEFT|KEY_RIGHT)){
            int dir=(keys&(KEY_L|KEY_LEFT))?hub::count-1:1;
            openHub(hub::order[(hub::slot(nav)+dir)%hub::count]);return;
        }
        for(int i=0;i<hub::count;i++)if(hit(ui::tab(i))){openHub(hub::order[i]);return;}
        if((down&KEY_X)||hit({175,0,145,24})){
            if(li.enabled)openService(services::Bots);else openHub(hub::PlaySetup);
            return;
        }
        int tiles=li.enabled?5:4;
        option(menu,tiles);
        for(int i=0;i<tiles;i++)if((ok&&menu==i)||hit(homeTile(i))){
            menu=i;
            if(i==0)enter(Days);
            if(i==1)enter(Options);
            if(i==2)start(Sprint);
            if(i==3)enter(Results);
            if(i==4)openService(services::PuzzleMenu);
            return;
        }
        return;
    }
    if(!showing(page)){
        if(back||hit({0,202,105,38})){
            if(page==Themes){enter(Options);p.menu=2;}
            else if(page==Summary)exitHub(2);
            else exitHub(page==Options?1:page==Results?3:0);
            return;
        }
        if(page==Themes){
            int delta=(keys&KEY_LEFT)?-5:(keys&KEY_RIGHT)?5:0;
            if(delta)p.theme=(p.theme+delta+motifCount)%motifCount;
            option(p.theme,motifCount);
            for(int i=0;i<5;i++){
                int pick=(p.theme/5)*5+i;
                if(pick<motifCount&&hit(rowBox(i))){p.theme=pick;down|=KEY_A;break;}
            }
            if(hit({110,204,95,36})){p.theme=(p.theme+motifCount-5)%motifCount;return;}
            if(hit({209,204,111,36})){p.theme=(p.theme+5)%motifCount;return;}
            if(down&KEY_A)start(Theme);
            return;
        }
        if(page==Summary){
            if(ok||hit({100,160,210,41}))start(Sprint);
            return;
        }
        if(page==Results){
            if(ok||hit({10,166,300,35}))trainer.openList(*this,false);
            return;
        }
        int count=number(page);
        option(p.menu,count);
        if(page==Options&&((keys&(KEY_LEFT|KEY_RIGHT))||hit({196,71,115,32}))){
            p.menu=1;p.band=(p.band+((keys&KEY_LEFT)?4:1))%5;return;
        }
        for(int i=0;i<count;i++){
            ui::Box b=page==Days?ui::Box{9,36+53*i,302,48}:rowBox(i);
            if(!(ok&&p.menu==i)&&!hit(b))continue;
            p.menu=i;
            if(page==Days){
                if(i==0)start(Official);
                if(i==1)start(Local);
                if(i==2){schedule(*this,now,true);p.notice=daily.pending?"":en::msg_please_wait;}
            }else{
                if(i==0)start(Adaptive);
                if(i==1)start(Range);
                if(i==2)enter(Themes);
                if(i==3)start(Review);
                if(i==4)trainer.openList(*this,false);
            }
            return;
        }
        return;
    }
    auto& game=p.task.game;
    auto move=[&](chess::Move m){
        p.selected=-1;
        bool first=!p.scored;
        bool legal=tactics::legal(game.current(),m);
        bool correct=p.attempt(m,now);
        if(p.remote()&&svc.rated&&first&&legal&&p.scored)submitTask(correct&&p.finished());
        if(!correct)return;
        auto& current=game.current();
        if(p.finished()&&mate(current))audio.play(audio::Effect::Mate);
        else audio.play(audio::moveSound(game.positions[game.cursor-1],current));
    };
    if(page==ChoosePiece){
        if(back||hit({0,203,104,37})){go(PlayBoard);return;}
        int types[]={chess::Queen,chess::Rook,chess::Bishop,chess::Knight};
        if(keys&KEY_LEFT)setting=(setting+3)%4;
        if(keys&KEY_RIGHT)setting=(setting+1)%4;
        for(int i=0;i<4;i++)if(hit(ui::promotion(i))){setting=i;down|=KEY_A;}
        if(down&KEY_A){int piece=types[setting];go(PlayBoard);move({p.selected,p.promotionTo,piece});}
        return;
    }
    auto leave=[&](){
        if(p.remote()){if(!svc.busy())openService(services::PuzzleMenu);return;}
        if(p.mode==Sprint)enter(Summary);
        else if(p.daily()){enter(Days);p.menu=p.mode==Local?1:0;}
        else{enter(Options);p.menu=p.mode==Review?3:int(p.mode);}
    };
    if(back&&p.selected>=0){p.selected=-1;return;}
    if(back||down&KEY_START||hit(tactics::control(0))){leave();return;}
    if(p.replyAt)return;
    if(p.remote()&&((down&KEY_R)||hit(tactics::control(4)))){
        if(svc.busy())return;
        if(svc.rated&&p.scored&&svc.pending.empty()&&li.connected()&&li.puzzleAccess){
            openService(services::PuzzleMenu);
            fetchService(services::Fetch::Batch,"/api/puzzle/batch/"+svc.theme+"?nb=1");
        }else leave();
        return;
    }
    if(p.remote()&&svc.rated&&((down&(KEY_X|KEY_Y|KEY_L|KEY_SELECT))||hit(tactics::control(1))||hit(tactics::control(2))||hit(tactics::control(3))||hit(tactics::control(5))))return;
    if((down&KEY_R)||hit(tactics::control(4))){
        if(p.daily()){enter(Days);p.menu=p.mode==Local?1:0;return;}
        if(!p.finished()&&!p.scored)p.record(false);
        if(!p.load(p.mode,daily.task,now,true)){
            auto msg=p.notice;leave();p.notice=msg;
        }
        return;
    }
    if(p.advanceAt)return;
    if((down&KEY_Y)||hit(tactics::control(3))){p.resetLine();return;}
    if((down&KEY_SELECT)||hit(tactics::control(1))){p.assist(false);return;}
    if((down&KEY_X)||hit(tactics::control(2))){
        if(p.reveal)p.resetLine();else p.assist(true);
        return;
    }
    if((down&KEY_L)||hit(tactics::control(5))){
        if(!p.finished()&&!p.reveal)p.assist(true);
        if(p.reveal&&game.cursor<game.moves.size())game.cursor++;
        return;
    }
    if(p.finished()||p.reveal)return;
    int view=game.positions[0].side>0?p.focus:63-p.focus;
    int x=view%8,y=view/8;
    if(keys&KEY_LEFT)x=std::max(0,x-1);
    if(keys&KEY_RIGHT)x=std::min(7,x+1);
    if(keys&KEY_UP)y=std::max(0,y-1);
    if(keys&KEY_DOWN)y=std::min(7,y+1);
    if(hit({40,0,240,240})){x=(t.px-40)/30;y=t.py/30;down|=KEY_A;}
    p.focus=p.square(x,y);
    if(!(down&KEY_A))return;
    auto& pos=game.current();
    if(pos.board[p.focus]*pos.side>0){p.selected=p.focus;return;}
    if(p.selected<0)return;
    for(auto m:pos.legal(p.selected)){
        if(m.to!=p.focus)continue;
        if(std::abs(pos.board[m.from])==chess::Pawn&&(m.to<8||m.to>=56)){
            p.promotionTo=p.focus;go(ChoosePiece);return;
        }
        move(m);return;
    }
    p.feedback="Illegal";
}

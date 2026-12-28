#include "../english.hpp"
#pragma once
#include "../ui/board_layout.hpp"
namespace lichess {
inline string keyboard(const char* label,bool secret=false,bool numeric=false){
    SwkbdState kb;swkbdInit(&kb,numeric?SWKBD_TYPE_NUMPAD:SWKBD_TYPE_NORMAL,2,numeric?32:secret?192:96);
    swkbdSetHintText(&kb,label);
    if(secret)swkbdSetPasswordMode(&kb,SWKBD_PASSWORD_HIDE_DELAY);
    char text[200]{};auto result=swkbdInputText(&kb,text,sizeof(text));
    string value;if(result==SWKBD_BUTTON_CONFIRM)value=text;
    clearBytes(text,sizeof(text));return value;
}
}
inline void App::onlineStep(){
    using namespace lichess;
    li.listen(page==Session::page&&!web.client.busy(),nowMs());
    li.pump(*this,nowMs());
    serviceTick();
    if(!li.restricted())return;
    if(li.peerLock)li.notice="Finish game in other edition";
    if(li.unknown&&!li.locked()&&page==0&&li.busy())return;
    if(bot.busy())bot.reset();
    trainer.reviewQueued=false;
    if(trainer.analyzer.busy()){trainer.analyzer.cancel();trainer.analyzer.poll();}
    if(page!=Session::page){
        if(page==24)stopImport();
        if(replaying){replaying=false;liReplay=false;reviewLive=false;flipped=humanSide==-1;}
        go(Session::page);
        li.show(Lobby);li.notice=en::msg_game_in_progress_fair_play;
    }
}
inline void App::liInput(u32 down,u32 keys,touchPosition t){
    using namespace lichess;
    auto& l=li;
    auto& m=l.match;
    bool touch=down&KEY_TOUCH;
    auto hit=[&](ui::Box b){return touch&&b.contains(t.px,t.py);};
    bool back=(down&KEY_B)||(hit(ui::cancel)&&!(l.screen==Schedule&&t.px>=199));
    if(l.screen==Lobby&&l.passive&&down&&(back||(down&KEY_X)||touch||(down&KEY_A))){
        bool inbox=touch?lineBox(1,5).contains(t.px,t.py):l.row==1&&(down&KEY_A);
        if(!inbox){l.passive=false;l.stream.cancel();l.lobbyAt=0;}
    }
    if(l.screen==lichess::Board){
        if(((down&KEY_B)||hit(cancelPlan))&&l.premove.from>=0){l.premove={};l.selected=-1;l.notice.clear();return;}
        if((down&KEY_B)&&l.selected>=0){l.selected=-1;return;}
        if((down&(KEY_START|KEY_B))||hit(ui::localMenu)){l.show(Actions);return;}
        if((down&KEY_X)||hit(ui::link)){l.show(MoveList);l.scroll=std::max(0,int(m.game.cursor)-12);return;}
        if(!l.maySelect()&&!l.mayPlan())return;
        int x=l.focus%8,y=l.focus/8;
        x=std::clamp(x+int(bool(keys&KEY_RIGHT))-int(bool(keys&KEY_LEFT)),0,7);
        y=std::clamp(y+int(bool(keys&KEY_DOWN))-int(bool(keys&KEY_UP)),0,7);
        l.focus=y*8+x;
        if(hit(ui::board))l.focus=(t.py-ui::board.y)/ui::touchSize*8+(t.px-ui::board.x)/ui::touchSize;
        else if(!(down&KEY_A))return;
        int sq=l.flipped()?63-l.focus:l.focus;
        auto p=m.game.current();
        if(l.mayPlan()){p.side=m.side;p.ep=-1;}
        if(l.premove.from>=0){l.premove={};l.notice.clear();}
        if(p.board[sq]*m.side>0){l.selected=sq==l.selected?-1:sq;return;}
        if(l.selected<0)return;
        chess::Move move{l.selected,sq,chess::Queen};
        if(!tactics::legal(p,move))return;
        if(abs(p.board[l.selected])==chess::Pawn&&(sq<8||sq>=56)){l.show(Promotion);return;}
        l.queueOrSend(move,nowMs());return;
    }
    if(l.screen==Promotion){
        if(back){l.show(lichess::Board);l.selected=-1;return;}
        if(keys&KEY_LEFT)l.row=(l.row+3)%4;
        if(keys&KEY_RIGHT)l.row=(l.row+1)%4;
        for(int i=0;i<4;i++)if(hit(ui::promotion(i))){l.row=i;down|=KEY_A;}
        if(down&KEY_A){
            const int types[]={chess::Queen,chess::Rook,chess::Bishop,chess::Knight};
            int promo=types[l.row];l.show(lichess::Board);
            l.queueOrSend({l.selected,l.flipped()?63-l.focus:l.focus,promo},nowMs());
        }
        return;
    }
    if(l.screen==History&&((down&(KEY_X|KEY_Y))||hit({90,204,230,36}))){
        if((down&KEY_X)||hit({90,204,121,36}))l.speedFilter=(l.speedFilter+1)%6;
        else l.resultFilter=(l.resultFilter+1)%4;
        l.filterHistory();return;
    }
    if(l.screen==Select&&touch)back=t.py>=213;
    if(back){
        switch(l.screen){
            case Select:if(l.chosen)go(0);break;
            case Welcome:go(0);break;
            case Lobby:
                if(l.checking||l.cancelling)return;
                if(l.peerLock)break;
                if(l.restricted()){if(!l.busy()){if(l.connected())l.refresh();else l.newQR();}break;}
                if(l.request.busy()&&l.request.job!=Job::Account&&l.request.job!=Job::Playing){l.request.cancel();wipe(l.candidate);}
                go(0);break;
            case Waiting:case Inbox:case Invite:l.stopSearch();break;
            case Login:case Token:
                l.camera.stop=true;l.oauth.cancel();l.request.cancel();wipe(l.candidate);
                if(l.active())l.show(lichess::Board);else l.show(Lobby);break;
            case Actions:case Confirm:case MoveList:case Disconnect:l.show(lichess::Board);break;
            case Ratings:l.show(lichess::Profile);break;
            case History:l.show(l.previous);break;
            case Details:l.show(History);break;
            case Finish:if(l.request.job==Job::Summary)l.request.cancel();l.needSummary=false;l.match=Match{};l.show(Lobby);break;
            case Spectate:l.stream.cancel();l.show(Standings);break;
            case Schedule:case Leaders:
                if(l.request.busy())l.request.cancel();
                l.show(Social);break;
            case Standings:
                if(l.request.busy())l.request.cancel();
                l.eventsData.offset=0;l.show(Schedule);break;
            case EventGames:l.show(Standings);break;
            case TimeMenu:l.show(Setup);break;
            case Directory:l.show(People);break;
            case ClearLocal:l.show(SignOut);break;
            case Options:case SignOut:l.show(Social);break;
            case lichess::Profile:
                if(l.request.busy())l.request.cancel();
                l.show(l.returnPage);break;
            default:if(l.request.busy())l.request.cancel();l.show(Lobby);break;
        }
        return;
    }
    auto& tour=l.eventsData;
    if(l.screen==Spectate)return;
    if(l.screen==Schedule||l.screen==Leaders||l.screen==EventGames||l.screen==Standings){
        if(l.busy())return;
        if(l.screen!=Standings&&((down&KEY_X)||hit(publicTab(1)))){
            if(l.screen==Schedule){tour.group=(tour.group+1)%3;tour.offset=0;l.row=0;}
            else if(l.screen==Leaders){tour.speed=(tour.speed+1)%4;l.loadLeaders();}
            return;
        }
        if(l.screen==Schedule&&(down&KEY_Y||hit({199,205,121,35}))){
            auto id=keyboard("Swiss tournament ID (8 characters)");
            if(gameId(id)){tour.swissId=id;l.publicGet(Job::Standings,"/api/swiss/"+id);}
            else if(!id.empty())l.notice="Check Swiss ID";
            return;
        }
        int delta=(keys&(KEY_L|KEY_LEFT))||hit(publicTab(0))?-4:(keys&(KEY_R|KEY_RIGHT))||hit(publicTab(2))?4:0;
        if(delta){
            auto& at=l.screen==Standings?tour.rankPage:tour.offset;
            int n=l.screen==Standings?int(tour.standings.size()):countPublic(l);
            at=std::clamp(at+delta,0,4*std::max(0,(n-1)/4));l.row=0;return;
        }
    }
    if(l.screen==Waiting||l.screen==Inbox){
        if(l.screen==Waiting&&((down&KEY_A)||hit(cancelSearch))&&!l.aiRequest&&!l.waitingAccept)l.stopSearch();
        return;
    }
    if(l.screen==Directory){
        int delta=(keys&(KEY_LEFT|KEY_L))||hit({0,0,60,40})?-1:(keys&(KEY_RIGHT|KEY_R))||hit({260,0,60,40})?1:0;
        if(delta){l.listPage=std::clamp(l.listPage+delta,0,std::max(0,(int(l.people().names.size())-1)/4));l.row=0;return;}
    }
    if(l.screen==Lobby&&!l.connected()&&!l.restricted()&&((down&KEY_Y)||hit({210,0,110,40}))){l.show(Social);return;}
    const int n=rows(l);
    if(!n)return;
    if(l.screen==History){
        int delta=(keys&(KEY_LEFT|KEY_L))||hit({0,0,60,40})?-4:(keys&(KEY_RIGHT|KEY_R))||hit({260,0,60,40})?4:0;
        if(delta){l.offset=std::clamp(l.offset+delta,0,4*((int(l.history.size())-1)/4));l.row=0;return;}
    }
    if(l.screen==MoveList){
        int delta=keys&(KEY_LEFT|KEY_L)?-12:keys&(KEY_RIGHT|KEY_R)?12:0;
        if(hit({10,166,146,34}))delta=-12;
        if(hit({164,166,146,34}))delta=12;
        if(delta)l.scroll=std::clamp(l.scroll+delta,0,std::max(0,int(m.game.cursor)-12));
        return;
    }
    if(l.screen==Lobby&&l.connected()&&!l.busy()&&!web.client.busy()&&((down&KEY_X)||hit({240,0,80,40}))){l.refresh();return;}
    if(l.screen==Lobby&&l.games.size()>1&&(keys&(KEY_L|KEY_R|KEY_LEFT|KEY_RIGHT))){
        l.gameIndex=(l.gameIndex+1)%l.games.size();return;
    }
    l.row=std::clamp(l.row,0,n-1);
    bool grid=l.screen==TimeMenu||(l.screen==Actions&&n>5);
    if(grid){
        if(keys&(KEY_LEFT|KEY_RIGHT))l.row=std::min(n-1,l.row^1);
        if(keys&KEY_UP)l.row=(l.row+n-2)%n;
        if(keys&KEY_DOWN)l.row=(l.row+2)%n;
    }else if(keys&KEY_UP)l.row=(l.row+n-1)%n;
    if(!grid&&(keys&KEY_DOWN))l.row=(l.row+1)%n;
    for(int i=0;i<n;++i)if(hit(l.screen==Select?pickBox(i):grid?timeBox(i):(l.screen==Schedule||l.screen==Leaders||l.screen==EventGames)?publicItem(i):lineBox(i,n))){l.row=i;down|=KEY_A;break;}
    if(!(down&KEY_A))return;
    int i=l.row;















    if(l.screen==Welcome){
        if(i){openHub(hub::Home);return;}
        if(l.enabled){l.newQR();return;}



    }
    if(l.screen==Lobby){
        if(l.peerLock){l.notice="Finish game in other edition";return;}
        if(l.checking||l.cancelling||l.request.busy()||(l.stream.busy()&&!l.stream.stop&&!l.passive)||web.client.busy()||trainer.analyzer.busy()){l.notice=en::msg_please_wait_alt;return;}
        if(l.detached||l.unknown){if(l.connected())l.refresh();else l.newQR();return;}
        if(!l.games.empty()){
            if(i==0)l.enter(l.games[l.gameIndex].id);
            else if(i==1)l.refresh();
            else if(i==2){l.gameIndex=(l.gameIndex+1)%l.games.size();}
            else l.notice=en::msg_fair_play_game_active;
            return;
        }
        if(!l.connected()){
            if(!i)l.newQR();
            if(i==1){auto name=keyboard("Lichess username");if(!name.empty())l.query(name);}
            if(i==2){if(l.remember)l.restore();else l.show(Token);}
            if(i==3)l.show(SignOut);
            return;
        }
        if(i==0){l.setup();l.show(Setup);}
        if(i==1){if(l.me.kid)l.notice="Challenges unavailable";else l.events(false);}
        if(i==2){l.returnPage=Lobby;l.presence.clear();l.view=l.me;l.show(lichess::Profile);}
        if(i==3)l.show(People);
        if(i==4)l.show(Social);
        return;
    }
    if(l.screen==Schedule){
        tour.selected=tour.schedule[tour.group][tour.offset+i];tour.swissId.clear();
        l.publicGet(Job::Standings,tour.selected.path());return;
    }
    if(l.screen==Leaders){l.query(tour.leaders[tour.offset+i].name);return;}
    if(l.screen==EventGames){
        if(tour.exports[tour.offset+i].convert(chosen)){liReplay=true;if(!prepareLibraryGame(false))liReplay=false;}
        else l.notice="Replay unavailable";
        return;
    }
    if(l.screen==Standings){
        if(i==0){l.publicGet(Job::EventGames,tour.selected.path()+"/games?pgnInJson=true&evals=false&clocks=false");return;}
        if(i==1){l.publicGet(Job::Standings,tour.selected.path());return;}
        if(!l.restricted()&&gameId(tour.watchId)){
            if(l.stream.start(Job::Spectate,"/api/stream/game/"+tour.watchId)){
                tour.received=false;l.show(Spectate);l.notice="Connecting ...";
            }else l.notice=l.stream.error;
        }
        return;
    }
    if(l.screen==Social){
        if(i==0){tour.offset=0;l.schedule();}
        if(i==1)l.loadLeaders();
        if(i==2)l.show(Options);
        if(i==3)openService(services::AI);
        if(i==4)l.show(SignOut);
        return;
    }
    if(l.screen==People){
        if(!i){auto name=keyboard("Lichess username");if(!name.empty())l.query(name);}
        else{l.group=i-1;l.listPage=0;l.show(Directory);}
        return;
    }
    if(l.screen==Directory){l.query(l.people().names[4*l.listPage+i]);return;}
    if(l.screen==Options){
        bool* opts[]={&l.options.premoves,&l.options.confirmDraw,&l.options.autoFlip,&l.options.latency};
        *opts[i]=!*opts[i];l.premove={};
        l.notice=l.options.write(l.vault.root)?"Saved":"SD write failed";return;
    }
    if(l.screen==ClearLocal){
        if(!i)l.show(SignOut);
        else if(!l.restricted()&&!l.busy())l.eraseLocalLists();
        return;
    }
    if(l.screen==SignOut){
        if(l.busy())return;
        if(i==0)l.newQR();else if(i==1)openService(services::Permissions);else if(i==3)l.show(ClearLocal);else l.logout();
        return;
    }
    if(l.screen==Login||l.screen==Token){
        if(l.request.busy())return;
        if(i==2){l.remember=!l.remember;return;}
        if(l.screen==Login){
            if(i==0){
                if(!l.oauth.valid(nowMs())){auto secret=keyboard("Lichess API token (board:play)",true);if(!secret.empty())l.login(secret);wipe(secret);return;}
                if(!l.camera.worker){
                    if(l.camera.start())l.notice=en::msg_scan_with_the_outer_camera;
                    else l.notice=en::msg_camera_unavailable;
                }
            }
            if(i==1)l.newQR(l.askPuzzles);
            if(i==3){l.camera.stop=true;l.oauth.cancel();l.show(Token);}
        }else if(i==3)l.newQR(l.askPuzzles);
        else{
            string s;
            if(!i)s=keyboard("Lichess API token (board:play)",true);
            else{
                auto pin=keyboard("32-digit transfer key",true,true);
                if(pin.size()==32)s=l.vault.load(pin);
                wipe(pin);
            }
            if(!s.empty())l.login(s,false,i==1);else l.notice=i?en::msg_invalid_import_or_code:en::msg_cancelled;
            wipe(s);
        }
        return;
    }
    if(l.screen==Ratings){
        if(!i)l.chart.next();
        else{l.chart.period=(l.chart.period+1)%4;l.chart.plot();}
        return;
    }
    if(l.screen==lichess::Profile){
        if(i==3&&l.friendAllowed()){
            bool drop=l.favorites.has(l.view.name);
            if(!drop&&l.favorites.names.size()>=12){l.notice="12 favorites. Remove one first";return;}
            l.notice=l.favorites.put(l.view.name,drop)?(drop?"Removed":"Saved on SD"):"SD write failed";return;
        }
        if(l.busy()){l.notice="Loading ...";return;}
        if(i==2){if(!web.client.busy())l.ratings();return;}
        if(!i)l.list(l.view.name);
        else if(l.friendAllowed()){l.setup(l.view.name);l.show(Setup);}
        else l.query(l.view.name);
        return;
    }
    if(l.screen==History){
        if(l.history[l.offset+i].convert(chosen))l.show(Details);
        else l.notice=en::msg_cannot_read_pgn;
        return;
    }
    if(l.screen==Details||l.screen==Finish){
        if(l.screen==Finish){
            if(l.restricted()){l.match=Match{};l.show(Lobby);l.refresh();return;}
            int count=rows(l);
            if(i==count-1){if(l.request.job==Job::Summary)l.request.cancel();l.needSummary=false;l.match=Match{};l.show(Lobby);return;}
            if(i==count-2){l.nextGame(false);return;}
            if(count==5&&i==2){l.nextGame(true);return;}
            if(!m.result||!m.game.cursor)return;
            chosen=m.archive();
        }
        if(!i){liReplay=true;if(!prepareLibraryGame(false))liReplay=false;}
        if(i==1){l.notice=online::saveGame(library,chosen);l.saved=online::saved(library,chosen.meta.id);}
        if(i==2){liReplay=true;exportChosen();}
        return;
    }
    if(l.screen==TimeMenu){
        int index=timeIndex(i);
        if(index==custom){
            auto spec=keyboard("Minutes+increment, e.g. 12+3");
            if(spec.empty())return;
            if(!l.setClock(spec)){l.notice=l.direct?"Use Blitz or slower":"Use Rapid or slower";return;}
        }else l.control=index;
        l.show(Setup);return;
    }
    if(l.screen==Setup){
        if(i==0){l.show(TimeMenu);for(int j=0;j<rows(l);j++)if(timeIndex(j)==l.control)l.row=j;return;}
        if(i==1){l.rated=!l.rated;return;}
        if(i==2){l.color=(l.color+1)%3;return;}
        if(!l.direct&&i==3){
            auto range=keyboard("Rating range, e.g. 1200-1600 or *");
            if(range.empty())return;
            if(range=="*")range.clear();
            if(validRange(range)){l.range=range;l.notice.clear();}else l.notice="Use 400-4000 or *";
            return;
        }
        if(i==n-1)l.events(true);
        return;
    }
    if(l.screen==Invite){
        if(l.request.busy()||!gameId(l.offer.id)||nowMs()>=l.offer.until)return;
        if(!i){if(l.send(Job::Decline,"/api/challenge/"+l.offer.id+"/decline"))l.removeOffer(l.offer.id);}
        else{
            l.joinId=l.offer.id;
            if(!l.rememberGame(true))return;
            if(l.send(Job::Accept,"/api/challenge/"+l.joinId+"/accept")){
                l.started=nowMs();l.waitingAccept=true;l.show(Waiting);
            }else{l.rememberGame(false);l.joinId.clear();}
        }
        return;
    }
    if(l.screen==Actions){
        if(!i){l.show(lichess::Board);return;}
        if(!l.inPlay()){
            if(i==1&&!l.invalid){l.retry=0;l.show(lichess::Board);}
            else l.show(Disconnect);
            return;
        }
        auto list=l.actions(nowMs());if(i>=list.count)return;
        auto choice=list.items[i];
        if(!choice.yes||(choice.job==Job::Draw&&!m.otherDraw&&!l.options.confirmDraw)){
            l.command(choice.job,choice.yes);return;
        }
        l.confirm=choice.job;l.confirmation=choice.text;
        l.confirmOffer=l.confirm==Job::Draw?m.otherDraw:m.otherUndo;
        l.show(Confirm);
        return;
    }
    if(l.screen==Disconnect){
        if(!l.connected()){
            l.request.cancel();l.stream.cancel();l.games.clear();l.match=Match{};
            l.detached=l.unknown=true;
            if(!i)l.newQR();else l.show(Lobby);
            return;
        }
        if(i==0){l.invalid=false;l.retry=0;l.show(lichess::Board);return;}
        l.stream.cancel();l.request.cancel();l.games.clear();l.match=Match{};l.show(Lobby);
        l.detached=true;l.checking=l.connected();
        l.notice=en::msg_server_clock_may_be_running;return;
    }
    if(l.screen==Confirm){
        if(i)l.command(l.confirm,true);
        else l.show(lichess::Board);
    }
}
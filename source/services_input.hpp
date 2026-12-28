#pragma once
#include "app.hpp"
#include "lichess/watch.hpp"
#include "opening_names.hpp"
#include "lichess/studies.hpp"

inline void App::openService(services::Screen dest){
    using namespace services;
    svc.root=li.vault.root;svc.account(li.me.id);
    svc.show(dest);
    svc.puzzleScreen=false;svc.fromReview=svc.localFallback=false;
    go(services::page);
    if(svc.rating.empty())svc.rating=li.connected()?li.me.rating[5]:"-";
    if(dest==PuzzleMenu&&!svc.pending.empty())svc.message="Check history for #"+svc.pending;
    if(dest==Explore||dest==Endings){
        svc.game.reset();svc.focus=52;svc.flipped=false;
        svc.summary.clear();svc.detail.clear();svc.source=0;
        if(dest==Endings){svc.lesson=0;svc.setEnding();}
        else svc.due=nowMs()+500;
    }
    if(dest==Television){
        svc.game.reset();svc.tvLive=true;svc.watchRetry=0;svc.flipped=false;
        svc.players[0]=svc.players[1]="";svc.clockText[0]=svc.clockText[1]="";
        svc.due=nowMs();svc.message="Connecting ...";
    }
    if(dest==Studies){
        svc.studyText.clear();svc.chapterOffsets.clear();studyLibrary(svc);
    }
    if(dest==Activity){
        svc.checkingResult=!svc.pending.empty();
        auto since=(osGetTime()-2208988800000ULL)-uint64_t(days[svc.period])*86400000;
        fetchService(Fetch::Activity,"/api/puzzle/activity?max=30"+(svc.checkingResult?"":"&since="+to_string(since)));
    }
    if(dest==Dashboard)fetchService(Fetch::Dashboard,"/api/puzzle/dashboard/"+to_string(days[svc.period]));
    if(dest==Retry)fetchService(Fetch::Replay,"/api/puzzle/replay/"+to_string(days[svc.period])+"/"+svc.theme);
}
inline void App::fetchService(services::Fetch type,const std::string& path,bool guard){
    using namespace services;
    // A user can select an exercise before the daily download has finished.
    // Keep only this read request. Never delay or replay a result submission.
    if(guard&&daily.pending&&li.enabled&&!li.restricted()&&!svc.busy()&&!li.busy()&&page==services::page){
        svc.afterDaily=type;svc.path=path;svc.message="Waiting for daily puzzle ...";return;
    }
    if(li.restricted()||!li.enabled||svc.busy()||li.busy()||web.client.busy()){
        svc.message="Please wait for the connection";return;
    }
    auto& r=li.request;
    svc.path=path;
    bool auth=type==Fetch::Batch||type==Fetch::Activity||type==Fetch::Replay||type==Fetch::Dashboard||type==Fetch::Explorer;
    if(auth&&!li.connected()){svc.message="Sign in to Lichess first";return;}
    if(guard&&li.connected()){
        svc.next=type;type=Fetch::Guard;
    }
    bool check=type==Fetch::Guard;
    if(!r.start(Job::Service,check?"/api/account/playing?nb=50":path,(auth||check)?li.token:string{})){
        svc.message=r.error;return;
    }
    svc.job=type;
    svc.message=check?"Checking games ...":"Loading ...";
}
inline void App::startTask(tactics::Task&& task,bool rated){
    auto& p=practice;
    if(task.game.moves.empty()||li.restricted())return;
    p.task=std::move(task);p.mode=tactics::Remote;p.row=-1;
    p.assisted=p.scored=p.reveal=false;p.attempts=0;p.motifsText=tactics::themeText(p.task.themes);
    p.resetLine();svc.rated=rated;svc.puzzleScreen=true;svc.change.clear();
    svc.message=rated?"Lichess rated":"Unrated practice";
    go(tactics::PlayBoard);
}
inline void App::submitTask(bool win){
    using namespace services;
    if(!svc.rated||!practice.remote()||!li.puzzleAccess||!li.connected()||li.me.id!=svc.owner||
       !li.enabled||li.restricted()||li.busy()||svc.busy()||!svc.pending.empty()||!svc.awaiting||
       !practice.scored||svc.expected!=practice.task.id||win!=practice.finished())return;
    svc.awaiting=false;
    if(!svc.mark(practice.task.id)){svc.message="SD error. Result not sent";return;}
    svc.won=win;
    string body=R"({"solutions":[{"id":")"+svc.pending+R"(","rated":true,"win":)"+(win?"true":"false")+"}]}";
    if(!li.request.start(Job::Solve,"/api/puzzle/batch/"+svc.theme+"?nb=0",li.token,body)){
        svc.resolve();svc.message="Not sent. "+li.request.error;return;
    }
    svc.job=Fetch::Post;svc.message="Saving result ...";
}
inline void App::serviceReply(){
    using namespace services;
    auto& s=svc;auto& r=li.request;
    const auto job=s.job;s.job=Fetch::Idle;
    if(r.stop||job==Fetch::Idle)return;
    if(job==Fetch::Post){
        auto result=parse(r.body);
        if(r.code==200&&r.error.empty()&&solvedRound(result.get(),s.pending,s.won,s.rating,s.change)){
            s.resolve();li.me.rating[5]=s.rating;s.message="Saved on Lichess";
        }else if(r.code==401||r.code==403||r.code==400||r.code==429){
            s.resolve();s.message=r.error;
            if(r.code==403)li.puzzleAccess=false;
            if(r.code==401)li.invalidToken();
        }else{
            s.message="Unconfirmed. Check history";
            s.checkingResult=true;
            fetchService(Fetch::Activity,"/api/puzzle/activity?max=30",false);
        }
        return;
    }
    bool analysisPage=page==training::Analysis;
    if(page!=services::page&&!s.taskPage(page)&&!analysisPage)return;
    if(!r.error.empty()||r.code!=200){
        if(job==Fetch::Guard){li.unknown=true;li.notice="Unable to verify game status";}
        if(r.code==401&&job!=Fetch::Cloud)li.invalidToken();
        if(r.code==403&&(job==Fetch::Batch||job==Fetch::Activity||job==Fetch::Dashboard||job==Fetch::Replay))
            li.puzzleAccess=false;
        s.message=r.code==404&&job==Fetch::Cloud?"No cloud evaluation":r.error.empty()?"Invalid response":r.error;
        if((job==Fetch::Cloud||job==Fetch::Tablebase)&&page==services::page&&!s.due&&!li.restricted())startLocalAnalysis();
        return;
    }
    if(job==Fetch::Study){
        if(li.restricted()||s.screen!=Studies)return;
        if(!chapters(s,r.body)){s.message="Unsupported study";return;}
        s.message=saveStudy(s)?"Saved on SD":"Opened in memory only";return;
    }
    if(job==Fetch::Activity){
        vector<Item> rows;
        if(!activity(r.body,rows,s.checkingResult?s.pending:string{})){s.message="Invalid puzzle history";return;}
        if(s.checkingResult){
            s.checkingResult=false;
            if(rows.empty()){s.message="Unconfirmed. Check again later";return;}
            s.resolve();s.message="Found in Lichess history";
            if(s.taskPage(page))return;
        }else s.message=rows.empty()?"No activity in this period":"Open a puzzle to practice";
        s.items=std::move(rows);s.row=0;return;
    }
    auto json=parse(r.body);auto p=json.get();
    if(job==Fetch::Guard){
        if(!li.ongoing(p)||json_array_size(get(p,"nowPlaying"))){
            li.unknown=li.games.empty();li.rememberGame(true);return;
        }
        auto next=s.next;s.next=Fetch::Idle;
        fetchService(next,s.path,false);return;
    }
    if(li.restricted()||!json_is_object(p)){s.message="Invalid response";return;}
    s.message.clear();
    if(job==Fetch::Batch||job==Fetch::Puzzle){
        auto entry=job==Fetch::Batch?json_array_get(get(p,"puzzles"),0):p;
        if(!entry){s.message="No matching puzzles";return;}
        char* body=json_dumps(entry,JSON_COMPACT);
        tactics::Task task;
        bool valid=body&&tactics::decodeDay(body,task);
        free(body);
        if(!valid||!puzzleId(task.id)){s.message="Invalid puzzle";return;}
        bool rated=job==Fetch::Batch;
        if(rated){
            int value=number(get(p,"glicko"),"rating");
            if(value>0)s.rating=to_string(value);
            s.expected=task.id;
        }
        s.awaiting=rated;startTask(std::move(task),rated);return;
    }
    if(job==Fetch::Dashboard){
        auto g=get(p,"global");int total=number(g,"nb"),wins=number(g,"firstWins");
        if(total<0||wins<0||wins>total){s.message="Invalid dashboard";return;}
        s.summary=to_string(wins)+" / "+to_string(total)+" first wins";
        s.detail=total?to_string(100LL*wins/total)+"% success":"No puzzles yet";
        auto themes=get(p,"themes");const char* key;json_t* entry;
        if(json_is_object(themes))json_object_foreach(themes,key,entry){
            if(!safeTheme(key))continue;
            auto t=get(entry,"results");int n=number(t,"nb"),w=number(t,"firstWins");
            if(n<=0||w<0||w>n)continue;
            int rate=100LL*w/n;
            s.items.push_back({tactics::themeText(key),to_string(w)+"/"+to_string(n)+"  "+to_string(rate)+"%",key,rate});
        }
        std::sort(s.items.begin(),s.items.end(),[](auto& a,auto& b){return a.value<b.value;});
        s.message="Lowest first · Select to retry";return;
    }
    if(job==Fetch::Replay){
        auto remaining=get(get(p,"replay"),"remaining");
        if(!json_is_array(remaining)){s.message="Invalid replay";return;}
        for(size_t i=0;i<json_array_size(remaining)&&i<100;i++){
            auto v=json_array_get(remaining,i);if(!json_is_string(v))continue;
            string id=json_string_value(v);
            if(puzzleId(id))s.items.push_back({"#"+id,"Practice",id});
        }
        s.message=s.items.empty()?"No missed puzzles":"Unrated practice";return;
    }
    positionReply(job,p);
}

inline void App::serviceTick(){
    using namespace services;
    if(page!=services::page||li.restricted()||!li.enabled)svc.afterDaily=Fetch::Idle;
    if(svc.afterDaily!=Fetch::Idle&&!daily.pending&&!web.client.busy()&&!li.busy()){
        auto read=svc.afterDaily;svc.afterDaily=Fetch::Idle;
        fetchService(read,svc.path);return;
    }
    if(li.restricted()){
        if(li.stream.job==Job::Watch)li.stream.cancel();
        if(svc.busy()&&svc.job!=Fetch::Post)li.request.cancel();
        svc.selected=-1;svc.due=0;return;
    }
    if(page==services::page&&svc.board()&&trainer.analyzer.poll()&&svc.message=="Analyzing ...")
        svc.message=trainer.analyzer.result.stockfish?(svc.localFallback?"Online unavailable · Stockfish 8":"Stockfish 8 · Local"):"Local engine";
    if(page!=services::page||!svc.due||nowMs()<svc.due||li.busy()||svc.busy()||web.client.busy())return;
    svc.due=0;
    if(svc.screen==Television){
        string path=svc.channel?string("/api/tv/")+channels[svc.channel]+"/feed":"/api/tv/feed";
        if(!li.stream.start(Job::Watch,path))tvClosed();
    }else if(svc.screen==Explore||svc.screen==Endings)queryPosition();
}

inline void App::serviceInput(u32 down,u32 keys,touchPosition t){
    using namespace services;
    auto& s=svc;
    auto hit=[&](ui::Box b){return (down&KEY_TOUCH)&&b.contains(t.px,t.py);};
    bool board=s.board();
    bool back=down&KEY_B||hit(board?ui::Box{0,0,40,52}:ui::Box{0,204,104,36});
    if(s.promotion>=0){
        if(back){s.promotion=s.selected=-1;return;}
        if(keys&KEY_LEFT)setting=(setting+3)%4;
        if(keys&KEY_RIGHT)setting=(setting+1)%4;
        for(int i=0;i<4;i++)if(hit(ui::promotion(i))){setting=i;down|=KEY_A;}
        if(down&KEY_A){
            const int kinds[]={chess::Queen,chess::Rook,chess::Bishop,chess::Knight};
            serviceMove({s.selected,s.promotion,kinds[setting]});
        }
        return;
    }
    if(back){
        if(s.selected>=0){s.selected=-1;return;}
        if(s.job==Fetch::Post){s.message="Saving result ...";return;}
        s.afterDaily=Fetch::Idle;
        if(s.busy())li.request.cancel();
        if(s.screen==Chapter){s.screen=Chapters;s.row=s.chapter;s.message="Choose a chapter";return;}
        if(s.screen==Chapters){openService(Studies);return;}
        if(s.screen==Studies){openHub(nav);return;}
        if(s.fromReview&&s.screen==Explore){
            trainer.analyzer.cancel();s.due=0;s.fromReview=false;
            trainer.reviewQueued=true;go(training::Analysis);return;
        }
        if(s.screen==Television){li.stream.cancel();openService(Channels);return;}
        if(s.screen==Channels||s.screen==Explore||s.screen==Endings||s.screen==Bots||s.screen==PuzzleMenu){
            trainer.analyzer.cancel();s.due=0;openHub(nav);return;
        }
        if(s.screen==AI){openService(Bots);return;}
        openService(PuzzleMenu);return;
    }
    if(board){boardInput(down,keys,t);return;}
    if(s.busy())return;
    const int count=s.count();
    int delta=keys&(KEY_L|KEY_LEFT)||hit({108,204,96,36})?-1:keys&(KEY_R|KEY_RIGHT)||hit({208,204,110,36})?1:0;
    bool byPeriod=s.screen==Activity||s.screen==Dashboard||s.screen==Retry;
    if(byPeriod&&((down&KEY_X)||hit({185,0,135,32}))){
        s.period=(s.period+1)%4;openService(s.screen);return;
    }
    if(count==0)return;
    if(keys&KEY_UP)s.row=(s.row+count-1)%count;
    if(keys&KEY_DOWN)s.row=(s.row+1)%count;
    if(delta)s.row=std::clamp(s.row+5*delta,0,count-1);
    for(int i=0;i<5;i++){
        int ix=(s.row/5)*5+i;
        if(ix<count&&hit({8,33+i*34,304,32})){s.row=ix;down|=KEY_A;break;}
    }
    if(!(down&KEY_A))return;
    int i=s.row;
    if(s.screen==Studies){
        if(!i){
            auto input=lichess::keyboard("Public study ID or link");
            if(input.empty())return;
            s.studyId=publicStudy(input);
            if(s.studyId.empty()){s.message="Invalid study ID";return;}
            fetchService(Fetch::Study,"/api/study/"+s.studyId+".pgn?clocks=false&comments=false&variations=false");
        }else{
            s.studyId=s.items[i].id;
            if(!readStudy(s))s.message="Unable to open study";
        }
        return;
    }
    if(s.screen==Chapters){
        if(!playChapter(s,i))s.message="Cannot load this chapter";
        return;
    }
    if(s.screen==Bots){
        if(i==0&&li.enabled)openService(AI);
        else openHub(hub::PlaySetup);
        return;
    }
    if(s.screen==AI){
        if(i==0)s.level=s.level%8+1;
        if(i==1)s.color=(s.color+1)%3;
        if(i==2)s.time=(s.time+1)%7;
        if(i==3){
            if(!li.connected()){openLi(lichess::Lobby);return;}
            if(!li.busy()&&!web.client.busy())li.startAI(s.level,s.time,s.color);
            if(li.searching)go(lichess::Session::page);
            else s.message=li.notice;
        }
        return;
    }
    if(s.screen==Channels){s.channel=i;openService(Television);return;}
    if(s.screen==PuzzleMenu){
        if(!li.connected()||!li.puzzleAccess){openService(Permissions);return;}
        if(i==0||i==1){
            if(!s.pending.empty()){openService(Activity);return;}
            s.theme="mix";openService(i==0?ConfirmRating:Topics);return;
        }
        if(i==2)openService(Activity);
        if(i==3)openService(Dashboard);
        if(i==4){s.theme="mix";openService(Retry);}
        return;
    }
    if(s.screen==Permissions){
        if(i==0){openLi(lichess::Login);li.newQR(true);}
        else openService(PuzzleMenu);
        return;
    }
    if(s.screen==Topics){s.theme=angles[i];openService(ConfirmRating);return;}
    if(s.screen==ConfirmRating){
        if(i==1){openService(PuzzleMenu);return;}
        if(!s.pending.empty()){openService(Activity);return;}
        fetchService(Fetch::Batch,"/api/puzzle/batch/"+s.theme+"?nb=1");return;
    }
    if(i>=int(s.items.size()))return;
    auto item=s.items[i];
    if(s.screen==Dashboard){
        s.theme=item.id;openService(Retry);return;
    }
    if(puzzleId(item.id))fetchService(Fetch::Puzzle,"/api/puzzle/"+item.id);
}
inline void App::tvClosed(){
    auto& s=svc;
    if(page!=services::page||s.screen!=services::Television)return;
    s.message="Stream lost. Retrying ...";
    s.due=lichess::nowMs()+(2000u<<std::min(s.watchRetry,4));
    if(online::lichessPaused()){s.due+=65000;s.message="Rate limit. Waiting ...";}
    s.watchRetry=std::min(s.watchRetry+1,4);
}
inline void App::tvEvent(const std::string& line){
    using namespace services;
    if(page!=services::page||svc.screen!=Television||li.restricted())return;
    auto data=parse(line);
    if(!readTV(svc,data.get()))return;
    svc.watchRetry=0;svc.message=svc.tvLive?"Live":"Replay";
}
inline void App::startLocalAnalysis(){
    auto& s=svc;
    if(li.restricted()||page!=services::page||!s.board()||s.screen==services::Television)return;
    auto& engine=trainer.analyzer;
    if(engine.busy()){engine.cancel();s.due=lichess::nowMs()+250;return;}
    s.key=services::fen(s.game.current());
    s.localFallback=s.source!=0;
    if(s.screen==services::Explore)s.summary=training::openingName(s.game);
    s.message=engine.start(s.game.current())?"Analyzing ...":"Analysis unavailable";
}
inline void App::queryPosition(){
    using namespace services;
    auto& s=svc;
    if(li.restricted()||s.busy()||li.busy())return;
    s.key=fen(s.game.current());
    s.localFallback=false;
    if(s.source==0||!li.enabled){startLocalAnalysis();return;}
    string encoded=escape(s.key);
    if(s.source==1){
        fetchService(Fetch::Cloud,"/api/cloud-eval?multiPv=3&fen="+encoded);return;
    }
    if(s.screen==Endings){
        fetchService(Fetch::Tablebase,"/table/standard?fen="+encoded);return;
    }
    string path=s.source==3?"/explore/masters?":"/explore/lichess?";
    path+="moves=6&topGames=0&fen="+encoded;
    if(s.source==2){
        path+="&recentGames=0";
        if(s.filter==1)path+="&speeds=blitz";
        if(s.filter==2)path+="&speeds=rapid,classical";
        if(s.filter==3)path+="&ratings=2000,2200,2500";
    }
    if(path==s.cacheKey){s.items=s.cache;s.summary=s.lastFen;s.detail=s.openingName;s.message="Cached";return;}
    fetchService(Fetch::Explorer,path);
}
inline void App::positionReply(services::Fetch job,json_t* p){
    using namespace services;
    auto& s=svc;
    if(s.key!=fen(s.game.current())||s.due)return;
    s.items.clear();s.row=0;
    if(job==Fetch::Cloud){
        s.summary=training::openingName(s.game);s.detail="Depth "+num(p,"depth");
        auto pvs=get(p,"pvs");
        for(size_t i=0;i<json_array_size(pvs)&&i<3;i++){
            auto pv=json_array_get(pvs,i);std::istringstream input(str(pv,"moves"));
            chess::Game g;g.reset(s.game.current());string moves,token;
            while(input>>token&&g.cursor<5&&playUci(g,token)){
                if(!moves.empty())moves+=" ";
                moves+=g.moves.back();
            }
            if(moves.empty())continue;
            string score=get(pv,"mate")?"Mate "+num(pv,"mate"):num(pv,"cp")+" cp";
            s.items.push_back({moves,score,{}});
        }
        if(s.items.empty())startLocalAnalysis();
        return;
    }
    bool tb=job==Fetch::Tablebase;
    if(tb){
        s.summary="Tablebase";s.detail="To move: "+str(p,"category");
    }else{
        auto op=get(p,"opening");
        s.summary=str(op,"eco")+" "+str(op,"name");
        if(s.summary==" ")s.summary=s.source==3?"Masters":"Lichess games";
        s.detail=outcomes(p);
    }
    auto moves=get(p,"moves");
    for(size_t i=0;i<json_array_size(moves)&&i<6;i++){
        auto move=json_array_get(moves,i);string san=str(move,"san");
        if(san.empty())continue;
        string cat=str(move,"category");
        s.items.push_back({san,tb?(cat=="loss"?"Win":cat=="win"?"Loss":cat=="draw"?"Draw":cat):outcomes(move),{}});
    }
    if(!tb){s.cache=s.items;s.cacheKey=s.path;s.lastFen=s.summary;s.openingName=s.detail;}
    if(s.items.empty())s.message="No moves found";
    else if(!tb)s.message=(s.source==3?"Masters":s.filter==1?"Blitz":s.filter==2?"Rapid + classical":s.filter==3?"2000+":"All games")+string("   /   White · Draw · Black");
}
inline void App::serviceMove(chess::Move m){
    auto& s=svc;
    if(li.restricted()||!s.game.play(m))return;
    auto& g=s.game;
    audio.play(audio::moveSound(g.positions[g.cursor-1],g.current()));
    s.selected=s.promotion=-1;s.focus=m.to;
    s.items.clear();s.detail.clear();s.summary.clear();
    trainer.analyzer.cancel();
    s.due=lichess::nowMs()+450;
    if(g.status()){s.due=0;s.message=g.status()==1?"Checkmate":"Draw";}
    else s.message="Position changed";
}
inline void App::boardInput(u32 down,u32 keys,touchPosition t){
    using namespace services;
    auto& s=svc;auto& g=s.game;
    auto hit=[&](int i){return (down&KEY_TOUCH)&&ui::Box{i<4?0:280,(i%4)*60,40,59}.contains(t.px,t.py);};
    bool tv=s.screen==Television;
    if((down&KEY_Y)||hit(1)){s.flipped=!s.flipped;s.selected=-1;return;}
    if(s.screen==Chapter){
        if(((down&KEY_L)||hit(2))&&g.cursor)--g.cursor;
        if(((down&KEY_R)||hit(3))&&g.cursor<g.moves.size())++g.cursor;
        if((down&KEY_X)||hit(4))g.cursor=0;
        return;
    }
    if((down&KEY_L)||hit(2)){
        if(g.cursor)g.cursor--;
        if(tv)s.tvLive=false;
        else{s.due=nowMs()+500;trainer.analyzer.cancel();s.items.clear();s.summary.clear();s.detail.clear();}
        s.selected=-1;return;
    }
    if((down&KEY_R)||hit(3)){
        if(g.cursor<g.moves.size())g.cursor++;
        if(tv)s.tvLive=g.cursor==g.moves.size();
        else{s.due=nowMs()+500;trainer.analyzer.cancel();s.items.clear();s.summary.clear();s.detail.clear();}
        s.selected=-1;return;
    }
    if(tv){
        if((down&KEY_X)||hit(4)){s.tvLive=true;g.cursor=g.moves.size();}
        return;
    }
    if(li.enabled&&((down&KEY_X)||hit(4))){
        s.source=(s.source+1)%(s.screen==Endings?3:4);
        s.items.clear();s.summary.clear();s.detail.clear();s.message.clear();s.due=nowMs()+300;
        trainer.analyzer.cancel();return;
    }
    if(hit(5)||(down&KEY_START)){
        if(s.screen==Endings){s.lesson=(s.lesson+1)%6;s.setEnding();}
        else if(li.enabled){s.filter=(s.filter+1)%4;s.source=2;}else return;
        s.selected=-1;s.items.clear();s.summary.clear();s.detail.clear();trainer.analyzer.cancel();s.due=nowMs()+500;return;
    }
    if(hit(6)||(down&KEY_SELECT)){
        if(s.screen==Endings)s.setEnding();else g.reset();
        trainer.analyzer.cancel();s.selected=-1;s.due=nowMs()+500;s.items.clear();s.summary.clear();s.detail.clear();return;
    }
    int view=s.flipped?63-s.focus:s.focus;
    int x=std::clamp(view%8+int(bool(keys&KEY_RIGHT))-int(bool(keys&KEY_LEFT)),0,7);
    int y=std::clamp(view/8+int(bool(keys&KEY_DOWN))-int(bool(keys&KEY_UP)),0,7);
    s.focus=s.flipped?63-y*8-x:y*8+x;
    if((down&KEY_TOUCH)&&ui::board.contains(t.px,t.py))s.focus=BoardGesture::cell(t.px,t.py,s.flipped);
    else if(!(down&KEY_A))return;
    auto& pos=g.current();
    if(pos.board[s.focus]*pos.side>0){s.selected=s.focus;return;}
    if(s.selected<0)return;
    for(auto m:pos.legal(s.selected))if(m.to==s.focus){
        if(abs(pos.board[m.from])==chess::Pawn&&(m.to<8||m.to>=56)){s.promotion=m.to;setting=0;}
        else serviceMove(m);
        return;
    }
}

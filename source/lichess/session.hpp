#include "../english.hpp"
#pragma once
#include "game_actions.hpp"
#include "players.hpp"
#include "tournaments.hpp"
#include "qr.hpp"
#include "ratings.hpp"
#include "../time_result.hpp"
namespace lichess {
enum Screen {Select,Welcome,Lobby,Login,Token,Profile,History,Details,Setup,Waiting,Inbox,Invite,Board,Actions,Confirm,Promotion,Finish,Disconnect,SignOut,MoveList,Ratings,TimeMenu,Options,People,Directory,Social,Schedule,Standings,EventGames,Leaders,Spectate,ClearLocal};
struct Session : Pairing {
    TournamentService eventsData;
    bool publicGet(Job job,const string& url){
        if(busy()||restricted()){notice="Please wait";return false;}
        if(!request.start(job,url)){notice=request.error;return false;}
        notice="Loading ...";return true;
    }
    void schedule(bool force=false){
        show(Schedule);
        if(force||!eventsData.updated||nowMs()>eventsData.updated+60000)publicGet(Job::Schedule,"/api/tournament");
    }
    void loadLeaders(){
        eventsData.leaders.clear();eventsData.offset=0;
        show(Leaders);publicGet(Job::Leaders,string("/api/player/top/20/")+eventsData.modes[eventsData.speed]);
    }
    void readTournament(Job j,Ms now){
        auto& t=eventsData;
        notice.clear();
        if(!request.error.empty()){notice=request.error;return;}
        if(j==Job::SwissResults||j==Job::EventGames){
            if(!t.records(request.body,j==Job::SwissResults)){notice="Invalid export";return;}
            if(j==Job::EventGames){show(EventGames);if(t.exports.empty())notice="No finished games";}
            return;
        }
        auto json=parse(request.body);auto p=json.get();
        if(j==Job::Schedule){
            if(!t.calendar(p,now,request.serverUtc))notice="Schedule unavailable";
        }else if(j==Job::Leaders){
            if(!t.ranking(p))notice="Ranking unavailable";
        }else if(j==Job::Standings){
            if(!t.swissId.empty()){
                Tournament swiss;
                if(!swiss.decode(p,0,now,0,true)||swiss.id!=t.swissId){notice="Standard Swiss only";return;}
                t.selected=swiss;t.watchId.clear();t.standings.clear();t.rankPage=0;
                show(Standings);
                if(swiss.group!=1)publicGet(Job::SwissResults,swiss.path()+"/results?nb=12");
            }else if(t.arena(p,now))show(Standings);
            else notice="Event unavailable";
        }
    }
    OnlineOptions options;
    PlayerList favorites,challenged,opponents;
    int group=0,listPage=0;
    Screen returnPage=Lobby;
    const PlayerList& people()const{return group==0?challenged:group==1?opponents:favorites;}
    string presence;
    bool flipped()const{return options.autoFlip&&match.side==-1;}
    bool friendAllowed()const{return connected()&&!me.kid&&me.id!=view.id&&!view.bot&&!view.kid;}
    ActionMenu actions(Ms t)const{return ActionMenu(match,t,request.busy());}
    bool confirmOffer=false;
    string confirmation;
    bool needSummary=false,wasPaused=false,verifyAfterLoss=false;
    Ms lastCheck=0,snapshotStarted=0;
    static constexpr Ms snapshotLimit=35000;
    bool awaitingTooLong(Ms now)const{
        return active()&&!match.ready&&stream.busy()&&stream.job==Job::Game&&!stream.stop&&
            snapshotStarted&&now>snapshotStarted&&now-snapshotStarted>=snapshotLimit;
    }
    std::vector<Invitation> queue;
    std::vector<string> seen;
    bool cancelling=false,passive=false;
    Ms lobbyAt=0,listenAfter=0;
    void listen(bool lobby,Ms now){
        if(!lobby||screen!=Lobby||!connected()||restricted()||me.kid||checking||wasPaused){
            if(passive){stream.cancel();passive=false;}
            lobbyAt=0;return;
        }
        if(!lobbyAt)lobbyAt=now;
        if(!busy()&&now>lobbyAt+1800&&now>listenAfter&&!online::lichessPaused()){
            if(stream.start(Job::Events,"/api/stream/event",token)){
                passive=true;joinId.clear();started=now;offer={};queue.clear();seen.clear();
            }else listenAfter=now+60000;
        }
    }
    string cancelId;
    void removeOffer(const string& id){
        queue.erase(std::remove_if(queue.begin(),queue.end(),[&](const Invitation& v){return v.id==id;}),queue.end());
        if(offer.id!=id)return;
        offer={};
        if(!queue.empty()){offer=queue.front();queue.erase(queue.begin());show(Invite);}
        else{show(Inbox);notice="Waiting for challenges";}
    }
    void pause(bool paused){
        if(paused){
            wasPaused=true;
            if(active())lost(nowMs());
            else if(searching||waitingAccept||screen==Invite||screen==Inbox)stopSearch();
        }else if(wasPaused){
            wasPaused=false;retry=0;
            if(active())verifyAfterLoss=true;
            else if(connected()&&!busy()&&!searching){unknown=true;refresh();}
        }
    }
    bool rematchable()const{
        auto& m=match;int i=m.side==1?1:0;
        return m.ended&&m.result&&!me.kid&&!m.ai&&m.titles[i]!="BOT"&&online::validName(m.players[i])&&
            !(m.seconds%60)&&validTime(m.seconds/60,m.increment,true);
    }
    void nextGame(bool rematch){
        if(restricted()||(rematch&&!rematchable()))return;
        if(request.job==Job::Summary)request.cancel();
        needSummary=false;
        setup(rematch?match.players[match.side==1?1:0]:string{});
        if(rematch){
            control=custom;minutes=match.seconds/60;increment=match.increment;
            rated=match.rated;color=match.side==1?2:1;
        }
        match=Match{};show(Setup);
        if(rematch)notice="New challenge";
    }
    static constexpr int page=53;
    Vault vault;
    Pipe request,stream;
    User me,view;
    RatingHistory chart;
    Matrix qr;
    Camera camera;
    OAuth oauth;
    string token,candidate,notice,lookup;
    std::vector<Archive> history,unfiltered;
    int speedFilter=0,resultFilter=0;
    static constexpr const char* speeds[]={"all","bullet","blitz","rapid","classical","correspondence"};
    static constexpr const char* scores[]={"all","wins","draws","losses"};
    void filterHistory(){
        row=offset=0;history.clear();
        for(const auto& g:unfiltered){
            if(speedFilter&&g.speed!=speeds[speedFilter])continue;
            string id=premium::lowerText(lookup);
            int result=g.winner.empty()?2:(g.winner=="white"?g.whiteId:g.blackId)==id?1:3;
            if(resultFilter&&result!=resultFilter)continue;
            history.push_back(g);
        }
        notice=history.empty()?"No matches":"";
    }
    std::vector<Ongoing> games;
    Invitation offer;
    Match match;
    Screen screen=Select,previous=Lobby;
    Job confirm=Job::None;
    int row=0,focus=52,selected=-1,offset=0,gameIndex=0,scroll=0;

    static constexpr bool enabled=true,chosen=true;



    bool remember=false,automatic=false;
    bool detached=false,transferring=false;
    bool aiRequest=false;
    bool otherGames=false,puzzleAccess=false,askPuzzles=false,unknown=false;
    bool peerLock=false;
    // Do not read another edition's account or attempt to change its lock.
    // 3DS runs one foreground application. Check the peer only on startup.
    static bool hasGameLock(const string& root){
        for(auto name:{"live.lock","live.lock.bak"}){
            struct stat st{};
            if(stat((root+name).c_str(),&st)==0)return st.st_size!=0;
            if(errno!=ENOENT)return true;
        }
        return false;
    }
    bool restricted()const{return locked()||unknown||peerLock;}
    bool searching=false,sent=false,checking=false,saved=false,low=false,waitingAccept=false,invalid=false;
    Ms retry=0,waitUntil=0;
    unsigned failures=0;
    // A user can tap again after the stream confirms BOTH plies even when
    // the previous HTTP response is still draining. A manually planned move waits for a new server position.
    bool deferred=false,refreshPending=false;
    Ms acknowledgedAt=0,confirmedMs=0,streamReadyAt=0;
    static constexpr Ms echoGrace=2200;
    static Ms reconnectDelay(unsigned n){
        // Fast first recovery, bounded exponential delay on persistent failure.
        return 250u<<std::min(n,6u);
    }
    Pipe::Timing lastPost{};
    unsigned reconnects=0;
    chess::Move premove{};
    bool mayPlan()const{
        return options.premoves&&inPlay()&&screen==Board&&match.side&&match.pending.empty()&&match.game.current().side!=match.side;
    }
    void queueOrSend(chess::Move m,Ms now){
        if(!mayPlan()){submit(m,now);return;}
        auto p=match.game.current();p.side=match.side;p.ep=-1;
        if(!tactics::legal(p,m))return;
        premove=m;selected=-1;notice="Premove";
    }
    bool maySelect()const{
        return inPlay()&&match.canMove()&&(!request.busy()||request.job==Job::Move||request.job==Job::Playing);
    }
    uint64_t targets(bool hints)const{
        if(!hints||selected<0||selected>=64||(!maySelect()&&!mayPlan())||screen!=Board)return 0;
        auto p=match.game.current();
        if(mayPlan()){p.side=match.side;p.ep=-1;}
        if(p.board[selected]*match.side<=0)return 0;
        uint64_t mask=0;
        p.generate(selected,[&](chess::Move m){mask|=uint64_t(1)<<m.to;});
        return mask;
    }
    void clearQueued(){
        if(deferred)match.pending.clear();
        deferred=false;
    }
    bool connected()const{return !token.empty()&&!me.id.empty();}
    bool active()const{return !match.id.empty()&&!match.ended;}
    bool locked()const{return detached||active()||searching||waitingAccept||cancelling||!games.empty();}
    bool table()const{return active()||screen==Finish;}
    Ms finalBoardUntil=0;
    void show(Screen s){
        if(s!=Board&&s!=Actions&&s!=MoveList)premove={};
        finalBoardUntil=0;row=0;screen=s;notice.clear();
    }
    bool busy()const{return request.busy()||stream.busy();}
    bool inPlay()const{return stream.job==Job::Game&&stream.busy()&&!stream.stop&&match.ready&&!match.ended;}







    void bind(online::Client& c){request.client=stream.client=&c;}
    void init(online::Client& c){
        bind(c);options.read(vault.root);




        remember=vault.stored();
        peerLock=hasGameLock(C3_OTHER_ROOT "/");
        unknown=hasGameLock(vault.root);
        if(peerLock){unknown=true;notice="Finish game in other edition";return;}



        if(enabled){restore();unknown|=request.busy()||remember;}
    }
    ~Session(){camera.stop=true;request.cancel();stream.cancel();wipe(token);wipe(candidate);}
    void restore(){
        if(!peerLock&&!connected()&&remember&&!busy()){
            auto s=vault.load();
            if(s.empty()){notice=en::msg_cannot_read_saved_login;return;}
            login(s,true);wipe(s);
        }
    }
    bool send(Job job,const string& path,const string& body={}){
        if(request.busy()){notice=en::msg_request_in_progress;return false;}
        bool pub=job==Job::Profile||job==Job::History||job==Job::Exchange;
        const string& auth=job==Job::Account?candidate:token;
        if(!pub&&auth.empty()){notice=en::msg_sign_in_first;return false;}
        if(!request.start(job,path,pub?string{}:auth,body)){notice=request.error;return false;}
        return true;
    }
    bool login(const string& s,bool startup=false,bool fromFile=false){
        if(peerLock||busy()||(locked()&&!detached))return false;
        if(s.size()<12||!secretChars(s)){notice=en::msg_invalid_token;return false;}
        automatic=startup;transferring=fromFile;candidate=s;notice=en::msg_checking_account;
        if(send(Job::Account,"/api/account"))return true;
        wipe(candidate);return false;
    }
    bool eraseLocalLists(){
        if(!connected()||restricted()||busy()||!online::validName(me.id))return false;
        bool ok=true;
        for(auto kind:{"favorites","sent","opponents"})for(auto suffix:{".txt",".txt.bak",".txt.tmp"}){
            auto path=vault.root+kind+"-"+me.id+suffix;
            if(remove(path.c_str())!=0&&errno!=ENOENT)ok=false;
        }
        // Never discard an unresolved rated puzzle submission.
        logout();
        if(!ok)notice=en::msg_delete_sd_file_manually;
        return ok&&!vault.stored();
    }
    void logout(){
        camera.stop=true;oauth.cancel();request.cancel();stream.cancel();wipe(token);wipe(candidate);
        puzzleAccess=askPuzzles=false;me={};view={};chart={};match={};history.clear();unfiltered.clear();games.clear();offer={};gameIndex=0;remember=false;
        favorites={};opponents={};challenged={};queue.clear();seen.clear();lookup.clear();
        show(Lobby);notice=vault.forget()?en::msg_signed_out:en::msg_delete_sd_file_manually;
    }
    void newQR(bool puzzles=false){
        askPuzzles=puzzles;
        camera.stop=true;show(Login);
        string url=oauth.begin(readSmall(vault.root+"callback.txt"),nowMs(),askPuzzles);
        if(url.empty()){
            qr.make("https://lichess.org/account/oauth/token");
            notice=en::msg_create_a_token_on_lichess_org;
        }else if(!qr.make(url)){oauth.cancel();notice=en::msg_qr_code_too_long;}
        else notice=en::msg_scan_with_your_phone;
    }
    void query(const string& user){
        if(!online::validName(user)||busy()){notice=en::msg_check_name_or_connection;return;}
        returnPage=screen==Directory||screen==Leaders?screen:Lobby;presence.clear();lookup=premium::lowerText(user);notice=en::msg_loading_profile;
        send(Job::Profile,"/api/user/"+lookup);
    }
    void ratings(){
        if(restricted()||busy()||!online::validName(view.id))return;
        if(!request.start(Job::Ratings,"/api/user/"+view.id+"/rating-history",connected()?token:string{})){
            notice=request.error;return;
        }
        notice="Loading ratings ...";
    }
    void list(const string& name){
        if(!online::validName(name)||busy()){notice=en::msg_select_a_player_first;return;}
        if(name==me.name)view=me;
        lookup=name;notice=en::msg_loading_games;
        send(Job::History,"/api/games/user/"+name+"?max=12&ongoing=false&finished=true&pgnInJson=true&evals=true&clocks=false&opening=true&literate=false");
    }
    void refresh(){
        if(!connected()||request.busy())return;
        notice=en::msg_checking_current_games;send(Job::Playing,"/api/account/playing?nb=50");
    }
    bool ongoing(json_t* root){
        auto a=get(root,"nowPlaying");if(!json_is_array(a)||json_array_size(a)>50)return false;
        games.clear();otherGames=false;gameIndex=0;
        for(size_t i=0;i<json_array_size(a)&&i<50;i++){
            Ongoing g;
            auto raw=json_array_get(a,i);
            if(g.decode(raw))games.push_back(g);
            else if(!json_is_object(raw)||!json_is_string(get(raw,"gameId"))){unknown=true;return false;}
            else otherGames=true;
        }
        return true;
    }
    void startAI(int level,int tc,int color){
        if(!connected()||busy()||restricted()||level<1||level>8||tc<0||tc>=7||color<0||color>2)return;
        auto& control=controls[tc];
        string form="level="+to_string(level)+"&clock.limit="+to_string(control.min*60)+
            "&clock.increment="+to_string(control.inc)+"&color="+(color==0?"white":color==1?"black":"random");
        if(!rememberGame(true))return;
        if(!send(Job::AI,"/api/challenge/ai",form)){rememberGame(false);return;}
        started=nowMs();this->control=tc;this->color=color==0?1:color==1?2:0;
        direct=true;target="Stockfish "+to_string(level);rated=false;
        show(Waiting);aiRequest=searching=sent=true;waitUntil=0;notice="Starting Lichess AI ...";
    }
    void events(bool seek){
        if(passive&&!seek){passive=false;started=nowMs();show(Inbox);notice="Waiting for challenges";return;}
        if(!connected()||busy()||locked()){notice=en::msg_check_active_game_first;return;}
        if((!seek||direct)&&me.kid){notice="Challenges unavailable";return;}
        if(seek&&(body().empty()||(direct&&(!online::validName(target)||premium::lowerText(target)==me.id)))){
            notice="Check challenge settings";return;
        }
        if(!stream.start(Job::Events,"/api/stream/event",token)){notice=stream.error;return;}
        queue.clear();seen.clear();started=nowMs();waitUntil=0;cancelling=false;cancelId.clear();
        show(seek?Waiting:Inbox);offer={};searching=seek;sent=false;sentId.clear();joinId.clear();waitingAccept=false;
        notice=seek?en::msg_connecting_to_lichess:en::msg_waiting_for_challenge;
    }
    void stopSearch(){
        passive=false;
        if(aiRequest||cancelling)return;
        bool uncertain=sent||waitingAccept;
        if(uncertain)unknown=true;
        offer={};queue.clear();
        // A challenge POST may already be accepted. Drain its response to
        // obtain the cancellation ID. Keep the event listener for this race.
        cancelling=uncertain;checking=true;searching=false;waitingAccept=false;
        if(gameId(sentId))cancelId=sentId;
        if(request.busy()&&request.job!=Job::Invite&&request.job!=Job::Accept)request.cancel();
        if(!uncertain)stream.cancel();
        show(Lobby);notice="Checking pairing ...";
        sentId.clear();sent=false;waitUntil=0;
    }
    bool rememberGame(bool on){
        auto path=vault.root+"live.lock";
        auto lock=online::readLink(path);
        string value=on?(me.id.empty()?string("active"):"u-"+me.id):string{};
        if(lock==value&&(on||!hasGameLock(vault.root)))return true;
        if(!online::writeLink(path,value)){notice="Fair play: SD write failed";return false;}
        return true;
    }
    void enter(string id){
        if(!gameId(id)||active()||!connected())return;
        stream.cancel();if(request.busy())request.cancel();
        passive=false;
        cancelling=aiRequest=verifyAfterLoss=needSummary=false;cancelId.clear();queue.clear();
        joinId.clear();sent=false;lastCheck=0;
        otherGames|=games.size()>1;searching=waitingAccept=checking=false;games.clear();offer={};sentId.clear();
        deferred=refreshPending=false;confirmedMs=acknowledgedAt=reconnects=0;lastPost={};
        streamReadyAt=0;
        rememberGame(true);premove={};match=Match{};match.id=id;selected=-1;focus=52;low=saved=invalid=false;
        show(Board);retry=waitUntil=failures=0;notice=en::msg_syncing;
    }
    void lost(Ms now){
        bool noSnapshot=!match.ready;
        stream.cancel();match.ready=false;match.claimAt=0;match.gone=false;selected=-1;premove={};
        clearQueued();refreshPending=false;
        if(request.busy()&&request.job==Job::Move&&match.pending.empty())request.cancel();
        if(screen==Promotion||screen==Confirm)show(Board);
        ++reconnects;
        if(noSnapshot&&failures>=1&&(!lastCheck||now>lastCheck+30000))verifyAfterLoss=true;
        if(streamReadyAt&&now>streamReadyAt+12000)failures=0;
        streamReadyAt=0;
        retry=now+reconnectDelay(failures);
        failures=std::min(failures+1,7u);notice=en::msg_reconnecting;
    }
    void event(json_t* e,Ms now){
        auto type=str(e,"type");
        if(type=="gameStart"){
            Ongoing g;if(!g.decode(get(e,"game"))){
                unknown=true;otherGames=true;rememberGame(true);stopSearch();return;
            }
            if(!joinId.empty()&&g.id!=joinId){otherGames=true;rememberGame(true);stopSearch();return;}
            enter(g.id);
        }else if(type=="challenge"){
            Invitation v;
            auto challenge=get(e,"challenge");
            if(str(get(challenge,"challenger"),"id")==me.id&&direct&&
               str(get(challenge,"destUser"),"id")==premium::lowerText(target)&&gameId(str(challenge,"id"))){
                if(cancelling)cancelId=str(challenge,"id");
                return;
            }
            if((!passive&&screen!=Inbox&&screen!=Invite)||me.kid||!v.decode(e,me.id))return;
            if(std::find(seen.begin(),seen.end(),v.id)!=seen.end())return;
            if(seen.size()>=48)seen.erase(seen.begin());
            seen.push_back(v.id);v.until=now+20000;
            if(screen==Inbox||passive){passive=false;offer=v;show(Invite);}
            else if(queue.size()<8)queue.push_back(v);
        }else if(type=="challengeDeclined"||type=="challengeCanceled"){
            auto id=str(get(e,"challenge"),"id");
            if(!id.empty()&&id==sentId){
                sentId.clear();stopSearch();notice=en::msg_challenge_closed;
            }else if(!id.empty()&&(screen==Invite||screen==Inbox))removeOffer(id);
        }
    }
    template<class App> void gameEvent(App& a,json_t* e,Ms now){
        if(match.ended)return;
        auto type=str(e,"type");
        if(type.empty()){lost(now);return;}
        if(type=="opponentGone"){match.presence(e,now);return;}
        if(type!="gameFull"&&type!="gameState")return;
        auto before=match.game.cursor;bool first=match.side==0;
        auto pending=match.pending;
        const bool resumed=!match.ready;
        if(!match.update(e,me.id,now)){lost(now);notice=en::msg_invalid_state_checking;return;}
        if(first&&!match.ai)opponents.put(match.players[match.side==1?1:0]);
        if(!pending.empty()&&match.pending.empty()&&match.game.cursor>before){
            confirmedMs=now>=match.sentAt?now-match.sentAt:0;
            acknowledgedAt=0;
        }
        if(acknowledgedAt&&match.pending.empty())acknowledgedAt=0;
        if(resumed){streamReadyAt=now;snapshotStarted=0;verifyAfterLoss=false;}
        if(match.game.cursor!=before||match.ended){
            clearQueued();
            failures=0;
        }
        if(type=="gameFull"){
            // Only a fresh snapshot obtained AFTER a completed, uncertain
            // command can release the same position for a new human attempt.
            if(refreshPending&&!pending.empty()&&before==match.game.cursor){
                match.pending.clear();
                acknowledgedAt=0;
            }
            refreshPending=false;
            notice.clear();focus=match.side==1?52:12;
            if(!pending.empty()&&match.pending.empty()&&match.game.cursor==before)notice=en::msg_move_unconfirmed;
        }
        bool advanced=match.game.cursor==before+1&&!first;
        audio::Effect effect=audio::Effect::Count;
        if(advanced)effect=audio::moveSound(match.game.positions[before],match.game.current());
        else if(first&&!match.game.cursor&&!match.ended)effect=audio::Effect::Start;
        if(screen==Confirm&&((confirm==Job::Draw&&match.otherDraw!=confirmOffer)||
            (confirm==Job::Takeback&&match.otherUndo!=confirmOffer)||before!=match.game.cursor))show(Board);
        if(before!=match.game.cursor){
            if(screen==Actions)row=0;
            selected=-1;notice.clear();if(screen==Promotion)show(Board);
            auto chosen=premove;premove={};
            if(chosen.from>=0&&advanced&&type=="gameState"&&!resumed&&options.premoves&&maySelect()){
                if(tactics::legal(match.game.current(),chosen))submit(chosen,now);
                else notice="Premove cancelled";
            }
        }
        if(match.ended){
            if(match.result){
                auto end=audio::resultSound(match.result,match.side);
                if(effect==audio::Effect::Count)a.audio.play(end);
                else a.audio.play(effect,end);
            }
            selected=-1;
            a.drag.cancel();
            stream.cancel();request.cancel();show(Finish);games.clear();unknown=otherGames;rememberGame(unknown);
            needSummary=match.result&&!otherGames;
            if(match.result){
                auto g=match.archive();
                saved=online::saved(a.library,g.meta.id)||a.library.save(g);
                return;
            }
        }
        if(effect!=audio::Effect::Count)a.audio.play(effect);
    }
    bool dispatch(Ms now){
        deferred=false;acknowledgedAt=0;
        if(!send(Job::Move,"/api/board/game/"+match.id+"/move/"+match.pending)){
            match.pending.clear();
            return false;
        }
        match.sentAt=now;selected=-1;notice.clear();
        return true;
    }
    bool submit(chess::Move m,Ms now){
        if(!maySelect()||match.queue(m,now).empty())return false;
        if(!request.busy())return dispatch(now);
        // The previous command is already proven by the stream. Its HTTP
        // reply cannot affect the new move. Discard it if it is still stuck.
        deferred=true;selected=-1;notice.clear();
        request.cancel();
        return true;
    }
    void command(Job job,bool yes){
        if(!inPlay()||request.busy()||!match.pending.empty()){
            notice=en::msg_wait_for_your_move;return;
        }
        auto list=actions(nowMs());
        for(int i=1;i<list.count;i++){
            auto a=list.items[i];
            if(a.job==job&&a.yes==yes){
                show(Board);premove={};
                send(job,"/api/board/game/"+match.id+"/"+a.path());return;
            }
        }
        show(Board);notice="Action no longer available";
    }
    void invalidToken(){
        wipe(token);wipe(candidate);me={};stream.cancel();searching=waitingAccept=checking=passive=cancelling=false;
        invalid=true;if(remember)vault.forget(false);remember=false;
        if(!active()){if(!games.empty())detached=true;games.clear();show(Lobby);}
        else{match.ready=false;unknown=true;show(Disconnect);}
        notice=en::msg_session_expired;
    }
    void completed(Ms now){
        auto job=request.job;
        if(job==Job::Move&&request.timing.measured)lastPost=request.timing;
        if(request.stop)return;
        if(job>=Job::Schedule&&job<=Job::SwissResults){readTournament(job,now);return;}
        if(job==Job::Summary){
            if(request.error.empty()&&match.ended){auto j=parse(request.body);match.summary(j.get());}
            return;
        }
        if(job==Job::Status){
            if(request.error.empty()&&screen==Profile){
                auto j=parse(request.body);auto u=json_array_get(j.get(),0);
                if(str(u,"id")==view.id&&json_is_boolean(get(u,"online")))
                    presence=json_is_true(get(u,"online"))?"Online":"Offline";
            }
            return;
        }
        if(job==Job::Playing&&active()){
            if(request.code==401){invalidToken();return;}
            if(request.error.empty()){
                auto j=parse(request.body);
                if(ongoing(j.get())){
                    for(auto& g:games)if(g.id!=match.id)otherGames=true;
                    games.clear();
                }
            }
            return; // Always recover the original ID, even when it has just finished.
        }
        // A server-confirmed move supersedes an obsolete HTTP failure.
        if(job==Job::Move&&match.pending.empty()&&request.code!=401){
            if(request.code==429)notice=request.error;
            return;
        }
        if(!request.error.empty()){
            if(job==Job::Playing&&request.code!=401){cancelling=false;unknown=true;notice="Cannot check games. Retry";return;}
            if(job==Job::AI){aiRequest=searching=sent=false;unknown=true;show(Lobby);refresh();notice=request.error;return;}
            if(job==Job::Account){
                wipe(candidate);
                if(automatic&&!connected())unknown=true;
                if(automatic&&request.code==401){invalidToken();return;}
            }
            if(request.code==401&&job!=Job::Account&&job!=Job::Exchange&&job!=Job::Profile&&job!=Job::History){invalidToken();return;}
            if(job==Job::Move&&!match.pending.empty()){
                if(request.code==400){
                    match.pending.clear();
                    lost(now);
                }else if(request.code==429||request.code==403){
                    match.pending.clear();
                }else{
                    // A timed-out POST may have reached Lichess. Keep the
                    // working stream open for a late acknowledgement.
                    acknowledgedAt=now;
                    notice=en::msg_checking_move;
                    return;
                }
            }
            if(searching||waitingAccept)stopSearch();
            notice=request.error;return;
        }
        if(job==Job::History){
            Lines l;history.clear();offset=0;
            auto emit=[&](string&& s){
                auto data=parse(s);Archive game;
                if(history.size()<12&&game.decode(data.get()))history.push_back(std::move(game));
                return bool(data);
            };
            bool ok=l.feed(request.body.data(),request.body.size(),emit)&&l.feed("\n",1,emit);
            if(ok&&!history.empty()){speedFilter=resultFilter=0;unfiltered=history;previous=screen;show(History);}
            else notice=ok?en::msg_no_standard_games:en::msg_invalid_game_data;
            return;
        }
        auto data=parse(request.body);auto p=data.get();
        if(job==Job::Exchange){
            auto s=str(p,"access_token");wipe(request.body);
            if(!login(s))notice=en::msg_sign_in_failed;
            wipe(s);return;
        }
        if(job==Job::Account){
            User u;
            if(!u.decode(p)||u.bot||(request.scopesSeen&&!request.boardScope)){
                wipe(candidate);notice=en::msg_human_account_board_play_required;return;
            }
            auto lockedAccount=online::readLink(vault.root+"live.lock");
            if(lockedAccount.rfind("u-",0)==0&&lockedAccount.substr(2)!=u.id){
                wipe(candidate);unknown=true;notice="Sign in to your game account";return;
            }
            bool persist=automatic||!remember||vault.save(candidate);
            if(!automatic&&!remember)persist=vault.forget(false);
            if(!persist){wipe(candidate);notice=en::msg_sd_error_try_without_saving;return;}
            if(transferring)remove((vault.root+"lichess.import").c_str());
            oauth.cancel();
            wipe(token);token.swap(candidate);
            puzzleAccess=request.puzzleRead&&request.puzzleWrite;
            askPuzzles=false;unknown=true;me=u;view=u;invalid=false;
            favorites.load(vault.root,"favorites",me.id);
            challenged.load(vault.root,"sent",me.id);
            opponents.load(vault.root,"opponents",me.id);
            if(!automatic)show(Lobby);
            automatic=false;
            refresh();return;
        }
        if(job==Job::Ratings){
            if(screen!=Profile||restricted())return;
            if(!chart.decode(p)){
                chart={};
                if(json_is_array(p)&&json_array_size(p)==0)notice=connected()?"No rating history":"No cached history";
                else notice="No usable rating data";
            }else show(Ratings);
            return;
        }
        if(job==Job::Profile){
            User u;
            if(!u.decode(p)||u.id!=lookup){notice=en::msg_profile_unavailable;return;}
            view=u;show(Profile);
            if(connected()&&!me.kid&&!view.kid&&view.id!=me.id)
                request.start(Job::Status,"/api/users/status?ids="+view.id);
            return;
        }
        if(job==Job::Playing){
            if(!ongoing(p)){unknown=true;notice=en::msg_history_unavailable;return;}
            unknown=otherGames&&games.empty();detached=false;rememberGame(unknown||!games.empty());
            notice=otherGames&&games.empty()?"Finish other games on Lichess":games.empty()?en::msg_connected_as+me.name:en::msg_resume_game;
            cancelling=false;
            if(restricted()&&!active()&&screen!=Waiting&&screen!=Finish&&screen!=Lobby){
                show(Lobby);notice="Check current games";
            }
            if(!games.empty()&&screen==Waiting)enter(games[0].id);
            else if(screen==Waiting)show(Lobby);
            return;
        }
        if(job==Job::AI){
            auto id=str(p,"id");searching=aiRequest=sent=false;
            if(gameId(id))enter(id);
            else{unknown=true;show(Lobby);refresh();}
            return;
        }
        if(job==Job::Seek){
            if(searching){waitUntil=now+3500;notice=en::msg_checking_pairing;}
            return;
        }
        if(job==Job::Invite){
            sentId=str(p,"id");if(sentId.empty())sentId=str(get(p,"challenge"),"id");
            if(!gameId(sentId)){stopSearch();notice=en::msg_challenge_unconfirmed;return;}
            challenged.put(target);
            if(cancelling){cancelId=sentId;sentId.clear();return;}
            joinId=sentId;waitUntil=now+20000;notice=en::msg_challenge_sent;return;
        }
        if(job==Job::Accept){
            if(json_is_true(get(p,"ok")))enter(joinId);
            else{stopSearch();notice=en::msg_acceptance_unconfirmed;}
            return;
        }
        if(job==Job::Move&&!match.pending.empty()){
            acknowledgedAt=now;
            if(!json_is_true(get(p,"ok")))notice=en::msg_checking_move;
        }
        if(job==Job::Resign||job==Job::Abort||job==Job::Draw||job==Job::Takeback||job==Job::ClaimWin||job==Job::ClaimDraw){
            if(!json_is_true(get(p,"ok")))notice=en::msg_action_unconfirmed;
            else if(job!=Job::Draw)match.sentAt=now;
        }
    }
    template<class App> void pump(App& a,Ms now){
        if(wasPaused)return;
        if(finalBoardUntil&&now>=finalBoardUntil)finalBoardUntil=0;
        if(camera.poll()&&!camera.stop&&screen==Login){
            auto body=oauth.consume(camera.result,now);wipe(camera.result);
            if(body.empty())notice=en::msg_invalid_return_code;
            else{notice=en::msg_connecting_to_lichess;send(Job::Exchange,"/api/token",body);wipe(body);}
        }
        if(screen==Login&&oauth.deadline&&!oauth.valid(now)){camera.stop=true;oauth.cancel();qr.size=0;notice=en::msg_expired_refresh_qr;}
        string line;
        while(stream.busy()&&!stream.stop&&stream.pop(line)){
            if(stream.job==Job::Watch){a.tvEvent(line);continue;}
            auto data=parse(line);
            if(stream.job==Job::Spectate){
                if(screen!=Spectate||restricted()||!eventsData.observe(data.get())){stream.cancel();notice="Stream unavailable";}
                else if(eventsData.received)notice="Delayed by 3 moves";
                continue;
            }
            if(stream.job==Job::Events){
                if(data)event(data.get(),now);
                else{stopSearch();notice="Invalid event stream";}
            }else if(active()){
                Ms at=stream.received&&stream.received<=now?stream.received:now;
#ifdef CHESS_BOARD_FIXTURES
                if(stream.simulate)at=now;
#endif
                gameEvent(a,data.get(),at);
                // Use presentation time after saving, even for an older queued event.
                if(screen==Finish&&match.result)
                    finalBoardUntil=std::max(now,nowMs())+premium::finalBoardMs;
            }
        }
        if(request.join()){
            if(request.job==Job::Service||request.job==Job::Solve)a.serviceReply();
            else if(deferred){
                if(request.code==401){clearQueued();invalidToken();}
                else if(inPlay()&&!match.pending.empty())dispatch(now);
                else clearQueued();
            }else completed(now);
            if(!request.busy())request.scrub();
        }
        if(stream.join()&&!stream.stop){
            if(stream.job==Job::Spectate){notice=stream.error.empty()?"Stream ended":stream.error;}
            else if(passive&&stream.code!=401){passive=false;listenAfter=now+60000;notice="Challenges offline";}
            else if(stream.job==Job::Watch)a.tvClosed();
            else if(stream.code==401)invalidToken();
            else if(active()){
                lost(now);
                if(stream.code==403||stream.code==404){invalid=true;notice=en::msg_game_unavailable;}
                else if(stream.code==429)notice=stream.error;
            }else{
                stopSearch();notice=stream.error.empty()?en::msg_disconnected:stream.error;
            }
        }
        if(screen==Invite){
            while(!offer.id.empty()&&now>=offer.until)removeOffer(offer.id);
        }
        if(searching&&!sent&&stream.opened&&!stream.stop&&!request.busy()){
            string body=this->body();
            if(!rememberGame(true)){stopSearch();notice="Cannot save game lock";return;}
            if(body.empty()||(direct&&!online::validName(target))||
               !send(direct?Job::Invite:Job::Seek,direct?"/api/challenge/"+target:"/api/board/seek",body)){
                stopSearch();notice=en::msg_search_failed;
            }else{sent=true;waitUntil=0;notice=direct?en::msg_sending_challenge:en::msg_searching;}
        }
        if(searching&&sent&&waitUntil&&now>=waitUntil){
            sentId.clear();stopSearch();
        }
        if(checking&&!request.busy()&&!online::lichessPaused()){
            if(!cancelId.empty()&&connected()){
                if(send(Job::Cancel,"/api/challenge/"+cancelId+"/cancel"))cancelId.clear();
            }else{
                stream.cancel();
                if(!stream.busy()||stream.join()){
                    checking=cancelling=false;show(Lobby);
                    if(connected())refresh();
                }
            }
        }
        if(!active()){
            if(needSummary&&screen==Finish&&!request.busy()&&!restricted()&&!online::lichessPaused()){
                needSummary=false;
                request.start(Job::Summary,"/game/export/"+match.id+"?moves=false&clocks=false&evals=false");
            }
            return;
        }
        // Keep-alive lines do not count as a usable game snapshot.
        if(awaitingTooLong(now))lost(now);
        if(verifyAfterLoss&&!request.busy()&&connected()&&!invalid&&!online::lichessPaused()){
            verifyAfterLoss=false;lastCheck=now;refresh();
        }
        if(inPlay()&&request.busy()&&request.job==Job::Move&&match.pending.empty()&&
           match.game.current().side==match.side&&now>match.sentAt+750)
            request.cancel();
        // The POST and game stream can finish in either order. The grace
        // period starts at the HTTP reply, never during the TLS handshake.
        if(inPlay()&&!match.pending.empty()&&acknowledgedAt&&now>acknowledgedAt&&
           now-acknowledgedAt>=echoGrace&&!request.busy())lost(now);
        if(!stream.busy()&&connected()&&!invalid&&now>=retry&&!online::lichessPaused()&&
           (!request.busy()||request.job==Job::Move||request.job==Job::Playing)){
            refreshPending=!match.pending.empty()&&(!request.busy()||request.job!=Job::Move);
            if(!stream.start(Job::Game,"/api/board/game/stream/"+match.id,token))lost(now);
            else snapshotStarted=now;
        }
        if(inPlay()&&match.game.current().side==match.side){
            auto ms=match.left(match.side==1?0:1,now);
            if(ms>10000)low=false;
            if(ms&&ms<=10000&&!low){low=true;a.audio.play(audio::Effect::Warning);}
        }
    }
};
}

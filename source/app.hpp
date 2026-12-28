#include "edition.hpp"
#include "ui/gesture.hpp"
#include "english.hpp"
#pragma once
#include "records.hpp"
#include "time_result.hpp"
#include "library.hpp"
#include "files.hpp"
#include "library_stats.hpp"
#include "online_app.hpp"
#include "training_app.hpp"
#include "tactics_online.hpp"
#include "tactics_session.hpp"
#include "hub.hpp"
#include "audio.hpp"
#include "preferences.hpp"
#include "live/local_table.hpp"
#include "lichess/services.hpp"
struct App {
    online::Session web;
    lichess::Session li;
    services::Service svc;
    void openService(services::Screen dest);
    void serviceInput(u32 down,u32 keys,touchPosition t);
    void serviceReply();
    void tvEvent(const std::string& line);
    void tvClosed();
    void serviceTick();
    void fetchService(services::Fetch type,const std::string& path,bool guard=true);
    void startTask(tactics::Task&& task,bool rated);
    void submitTask(bool win);
    void queryPosition();
    void positionReply(services::Fetch job,json_t* p);
    void startLocalAnalysis();
    void boardInput(u32 down,u32 keys,touchPosition t);
    void serviceMove(chess::Move m);
    bool liReplay=false;
    void liInput(u32 down,u32 keys,touchPosition t);
    void onlineStep();
    void openLi(lichess::Screen s){
        li.bind(web.client);
        li.show(s);go(lichess::Session::page);
        if(s==lichess::Lobby&&li.enabled)li.restore();
    }
    training::Session trainer;
    tactics::Session practice;
    tactics::DailyCache daily;
    premium::Clock clock;
    bool systemPaused=false;
    live::TableUI table;
    static constexpr int Table=50,Info=51,ConfirmRestart=52;
    bool about=false;
    int onlineParent=hub::Extras;
    int libraryParent=0;
    audio::AudioManager audio;
    bool warned[2]{}, testWarned[2]{};
    bool audioDirty=false;
    u64 audioSaveAt=0;
    premium::PlayerData player;
    premium::PlayerData stats;
    premium::Library library;
    premium::LibraryMeta currentMeta;
    premium::LibraryGame chosen;
    chess::Position detailPosition;
    size_t previewIndex=0;
    int detailFull=1,detailFirstSide=1;
    bool previewLoading=false;
    premium::Filter filter=premium::Filter::All;
    std::vector<premium::LibraryMeta> entries;
    bool moreGames=false,hasPrevious=false,resumeLoading=false;
    bool pendingSave=false;
    uint64_t retryAt=0;
    int libraryIndex=0,detailAction=0;
    size_t undoFloor=0;
    uint64_t activityLast=0,elapsed=0;
    std::string browserPath="sdmc:/",importPath,notice;
    std::vector<premium::BrowserEntry> files;
    bool moreFiles=false,previousFiles=false;
    int fileIndex=0,importStage=0,importCount=0,validatedCount=0,duplicates=0;
    FILE* importFile=nullptr;
    void browserLoad(const std::string* anchor=nullptr,bool backwards=false){
        std::string copy;if(anchor){copy=*anchor;anchor=&copy;}
        files=premium::browserPage(browserPath,anchor,backwards,moreFiles);
        previousFiles=anchor!=nullptr&&!backwards;
        if(backwards){previousFiles=moreFiles;moreFiles=true;}
        fileIndex=setting=0;
    }
    void browserTurn(bool backwards){
        if(files.empty()||(backwards?!previousFiles:!moreFiles))return;
        std::string key=backwards?files.front().key:files.back().key;browserLoad(&key,backwards);
    }
    void browserUp(){
        if(browserPath=="sdmc:/")return;
        size_t slash=browserPath.find_last_of('/');
        browserPath=slash<=5?"sdmc:/":browserPath.substr(0,slash);browserLoad();
    }
    void startImport(const std::string& path){
        if(importFile)fclose(importFile);
        importFile=fopen(path.c_str(),"rb");importPath=path;importCount=validatedCount=duplicates=0;
        if(!importFile){notice="Cannot open PGN";importStage=0;go(24);return;}
        importStage=1;notice.clear();go(24);
    }
    void stopImport(){
        if(importFile){fclose(importFile);importFile=nullptr;}importStage=0;
    }
    void importStep(){
        if(page!=24||!importStage||!importFile)return;
        std::string raw,error;int r=premium::readPgnChunk(importFile,raw,error);
        premium::PgnGame p;
        if(r<0||(r>0&&!premium::parsePgn(raw,p,error))){
            notice=(importStage==1?"Import rejected: ":"Import stopped: ")+error;
            if(importStage==2)notice+=" ("+std::to_string(importCount)+" saved)";
            stopImport();return;
        }
        if(r==0){
            if(importStage==1){
                if(!validatedCount){notice="No games found";stopImport();return;}
                fclose(importFile);importFile=fopen(importPath.c_str(),"rb");
                if(!importFile){notice="Cannot reopen PGN";stopImport();return;}
                importStage=2;
            }else{
                notice=std::to_string(importCount)+" games imported";
                if(duplicates)notice+=", "+std::to_string(duplicates)+" skipped";
                stopImport();
            }
            return;
        }
        if(importStage==1){validatedCount++;return;}
        auto id=lichess::fromSite(p.site);



        if(!id.empty()&&online::saved(library,id)){duplicates++;return;}
        auto g=premium::importedGame(p,id.empty()?library.newId():id,raw);
        if(!id.empty())g.meta.source=id.rfind("li-",0)==0?premium::Source::Lichess:premium::Source::External;
        if(!library.save(g)){notice="Save failed; "+std::to_string(importCount)+" games imported";stopImport();return;}
        importCount++;
    }
    void exportChosen(){
        ensureDir();std::string dir=C3_ROOT "/exports";mkdir(dir.c_str(),0777);
        std::string path;for(int i=0;i<10000;i++){
            path=dir+"/"+chosen.meta.id+(i?"-"+std::to_string(i):"")+".pgn";
            if(!library.exists(path))break;
            path.clear();
        }
        if(path.empty()){notice="No free export filename";go(26);return;}
        std::string tmp=path+".tmp",error;FILE* f=fopen(tmp.c_str(),"wb");
        if(!f){notice="Cannot create export";go(26);return;}
        bool ok=(chosen.meta.source==premium::Source::External||chosen.meta.source==premium::Source::Lichess)&&!chosen.original.empty()
            ?fwrite(chosen.original.data(),1,chosen.original.size(),f)==chosen.original.size()
            :premium::writePgn(f,premium::asPgn(chosen),error);
        if(fflush(f)!=0)ok=false;
        if(fclose(f)!=0)ok=false;
        if(!ok||library.exists(path)||rename(tmp.c_str(),path.c_str())!=0){
            remove(tmp.c_str());notice="Export failed";go(26);return;
        }
        notice=path;go(26);
    }
    chess::Game game,replay;
    engine::Bot bot;
    bool animations=true,coords=true,hints=true,flipped=false;
    bool inCheck=false;
    bool playing=false,replaying=false,recorded=false,saveError=false,setupNeeded=false,timedOut=false;
    int theme=0,control=2,gameControl=0,colorChoice=0,humanSide=1,gameLevel=2;
    int page=0,nav=0,menu=0,setting=0,focus=52,selected=-1;
    int promotionFrom=-1,promotionTo=-1,promotionChoice=0;
    int historyIndex=0,historyOffset=0,moveOffset=0;
    bool replayAuto=false,reviewLive=false;
    uint64_t replayNext=0;
    size_t replayLoadIndex=0;
    int replayDestination=1;
    bool replayLoadFailed=false;
    BoardGesture drag;
    chess::Move premove{};
    struct InputBoard {
        const chess::Position* pos=nullptr;
        int selected=-1;
        bool flip=false;
        int owner=0;
    };
    InputBoard inputBoard()const{
        if(page==services::page&&svc.board()&&svc.screen!=services::Television&&svc.screen!=services::Chapter&&svc.promotion<0)
            return {&svc.game.current(),svc.selected,svc.flipped};
        if(page==1&&playing&&!replaying&&result.empty())
            return {&game.current(),selected,flipped,humanSide};
        if(page==Table&&table.mode==live::Board&&table.controller.status==live::Status::Playing)
            return {&table.controller.view.game.current(),table.selected,false};
        if(page==lichess::Session::page&&li.screen==lichess::Board&&(li.maySelect()||li.mayPlan()))
            return {&li.match.game.current(),li.selected,li.flipped(),li.match.side};
        if(page==training::Board&&!trainer.replyAt&&!trainer.finished())
            return {&trainer.lesson.current(),trainer.selected,trainer.flipped()};
        if(page==tactics::PlayBoard&&!practice.replyAt&&!practice.advanceAt&&!practice.reveal&&!practice.finished())
            return {&practice.task.game.current(),practice.selected,practice.task.game.positions.front().side<0};
        return {};
    }
    // A drag only produces a destination tap on release. The board handlers
    // retain responsibility for legality, promotion, clocks, sound and POST.
    bool pointer(u32& down,u32 repeat,touchPosition& t,bool held){
        if((down|repeat)&~KEY_TOUCH){drag.cancel();return false;}
        if(down&KEY_TOUCH){
            drag.cancel();
            if(!ui::board.contains(t.px,t.py))return false;
            auto b=inputBoard();
            if(!b.pos)return false;
            int sq=BoardGesture::cell(t.px,t.py,b.flip);
            int value=b.pos->board[sq];
            if(value*(b.owner?b.owner:b.pos->side)>0)drag.begin(t.px,t.py,sq,value,b.flip);
            return false;
        }
        if(drag.origin<0)return false;
        auto b=inputBoard();
        if(!b.pos||b.selected!=drag.origin||b.flip!=drag.rotated||b.pos->board[drag.origin]!=drag.sprite){
            drag.cancel();return true;
        }
        if(held){drag.track(t.px,t.py);return true;}
        bool drop=drag.dragging&&drag.target>=0&&drag.target!=drag.origin;
        drag.cancel();
        if(!drop)return true;
        bool valid=false;
        auto position=*b.pos;
        if(b.owner&&b.owner!=position.side){position.side=b.owner;position.ep=-1;}
        position.generate(b.selected,[&](chess::Move m){if(m.to==drag.target)valid=true;});
        if(!valid)return true;
        t.px=drag.x;t.py=drag.y;down|=KEY_TOUCH;
        return false;
    }
    u64 botStart=0,animationStart=0;
    unsigned botDelay=300;
    chess::Move animationMove{};
    int animationPiece=0;
    std::string result;
    std::vector<chess::Move> targets;
    std::vector<premium::ClockCore> clockUndo;
    static constexpr const char* dataPath=C3_ROOT "/player-v2.txt";
    static constexpr const char* backupPath=C3_ROOT "/player-v2.bak";
    static const char* levelName(int n){static const char* names[]={"Beginner","Easy","Medium","Hard"};return n>=4&&n<12?engine::profiles[n-4].name:n>=0&&n<4?names[n]:"Unknown";}
    static const char* controlName(int n){
        static const char* names[]={"Unlimited","3 min","5 min","10 min","15 min","3 + 2","5 + 3","10 + 5"};
        return names[n];
    }
    static const char* colorName(int n){return n==0?"White":n==1?"Black":"Random";}
    static std::string timeLabel(const premium::LibraryMeta& m){
        if(m.source==premium::Source::External||m.source==premium::Source::Lichess)return online::timeLabel(m.timeControl);
        if(m.control>=0)return controlName(m.control);
        if(m.timeControl=="-")return "Unlimited";
        return m.timeControl.empty()?"Unknown time":m.timeControl.substr(0,20)+" s";
    }
    void refreshStats(){
        stats=premium::libraryStats(player,library);
    }
    void migrateHistory(){
        ensureDir();library.ensure();
        std::string marker=library.root+"/migration-v03.done";
        if(library.exists(marker)){refreshStats();return;}
        bool complete=true;
        for(size_t i=0;i<player.history.size();i++){
            char id[32];snprintf(id,sizeof(id),"legacy-%03zu",i);
            premium::LibraryGame g;if(library.load(id,g,true))continue;
            const auto& r=player.history[i];auto& m=g.meta;m.id=id;m.source=premium::Source::Legacy;
            m.date=r.date.size()==10?r.date:"????.??.??";
            for(char& c:m.date)if(c=='-')c='.';
            m.white=r.humanSide==1?r.name:"Chess3DS Bot";m.black=r.humanSide==-1?r.name:"Chess3DS Bot";
            m.humanSide=r.humanSide;m.level=r.level;m.control=r.control;m.outcome=r.outcome;g.moves=r.moves;
            if(!library.save(g)){saveError=true;complete=false;}
        }
        if(complete){
            std::string tmp=marker+".tmp";FILE* f=fopen(tmp.c_str(),"wb");
            if(!f)saveError=true;
            else{
                bool ok=fputs("0.3 history migrated\n",f)>=0;
                if(fclose(f)!=0)ok=false;
                if(!ok||rename(tmp.c_str(),marker.c_str())!=0)saveError=true;
            }
        }
        refreshStats();
    }
    bool saveCurrent(){
        if(!playing||currentMeta.id.empty())return false;
        premium::LibraryGame g;g.meta=currentMeta;g.meta.active=result.empty();g.meta.duration=elapsed;
        g.meta.remaining[0]=clock.remaining[0];g.meta.remaining[1]=clock.remaining[1];
        g.meta.outcome=result=="White wins"?1:result=="Black wins"?2:result=="Draw"?3:0;
        g.moves.reserve(game.cursor);
        for(size_t i=1;i<=game.cursor;i++)g.moves.push_back(game.positions[i].last);
        if(!undoFloor&&clockUndo.size()==game.cursor){
            for(const auto& c:clockUndo)g.clocks.push_back({c.remaining[0],c.remaining[1]});
        }
        g.meta.plies=int(g.moves.size());
        bool ok=library.save(g);saveError=!ok;pendingSave=!ok;
        if(!ok)retryAt=premium::Clock::now()+2000;
        return ok;
    }
    void trackActivity(){
        uint64_t now=premium::Clock::now();
        if(activityLast&&clockRunning()&&now>=activityLast)elapsed+=now-activityLast;
        activityLast=now;
    }
    void loadLibraryPage(const premium::LibraryMeta* anchor=nullptr,bool backwards=false){
        premium::LibraryMeta copy;if(anchor){copy=*anchor;anchor=&copy;}
        entries=library.page(filter,anchor,backwards,moreGames);
        hasPrevious=anchor!=nullptr&&!backwards;
        if(backwards)hasPrevious=moreGames;
        if(backwards)moreGames=true;
        libraryIndex=0;setting=0;
    }
    void libraryTurn(bool backwards){
        if(entries.empty()||(backwards?!hasPrevious:!moreGames))return;
        auto anchor=backwards?entries.front():entries.back();loadLibraryPage(&anchor,backwards);
    }
    bool timed()const{return premium::controls[gameControl].minutes>0;}
    bool boardCacheCheck(const chess::Position& p)const{
        return &p==&game.current()?inCheck:p.check(p.side);
    }
    const chess::Game& boardGame()const{return replaying?replay:game;}
    bool detailBoard()const{return page==16||page==22||page==25;}
    const chess::Position& displayPosition()const{return detailBoard()?detailPosition:boardGame().current();}
    void loadDetail(){
        int half=0,full=1;std::string error;
        if(!chess::parseFen(chosen.meta.fen,detailPosition,half,full,error)){notice="Invalid starting position";go(26);return;}
        detailFull=full;detailFirstSide=detailPosition.side;
        previewIndex=0;previewLoading=true;replayLoadFailed=false;go(19);
    }
    bool clockRunning()const{return playing&&!systemPaused&&!replaying&&result.empty()&&(page==1||page==10);}
    static void ensureDir(){mkdir("sdmc:/3ds",0777);mkdir(C3_ROOT,0777);}
    bool saveData(){
        ensureDir();const char* tmp=C3_ROOT "/player-v2.tmp";
        FILE* f=fopen(tmp,"w");if(!f){saveError=true;return false;}
        bool ok=player.save(f);if(fflush(f)!=0)ok=false;if(fclose(f)!=0)ok=false;
        if(!ok){saveError=true;return false;}
        FILE* old=fopen(dataPath,"r");
        if(old){fclose(old);remove(backupPath);
            if(rename(dataPath,backupPath)!=0){saveError=true;return false;}}
        if(rename(tmp,dataPath)!=0){rename(backupPath,dataPath);saveError=true;return false;}
        saveError=false;return true;
    }
    static constexpr const char* settingsPath=C3_ROOT "/settings.txt";
    bool settingsError=false;
    void saveSettings(){
        ensureDir();
        premium::Preferences prefs{coords,hints,flipped,player.games,bot.level,colorChoice,
            audio.enabled,audio.volume,animations,control,theme,player.name,
            audio.chessSounds,audio.menu,audio.warnings,bot.extended};
        settingsError=!prefs.write(settingsPath);
    }
    void load(){
        trainer.progress.load(trainer.path);
        premium::Preferences prefs;
        bool hadSettings=prefs.restore(settingsPath);
        if(hadSettings){
            coords=prefs.coords;hints=prefs.hints;flipped=prefs.flip;
            bot.level=prefs.level;colorChoice=prefs.color;player.name=prefs.name;
            audio.enabled=prefs.sound;audio.volume=prefs.volume;animations=prefs.animation;
            control=prefs.control;theme=prefs.theme;
            audio.chessSounds=prefs.pieces;audio.menu=prefs.menu;audio.warnings=prefs.warnings;
            bot.extended=prefs.extended;
        }
        FILE* f=nullptr;
        bool loaded=false;
        f=fopen(dataPath,"r");if(f){loaded=player.load(f);fclose(f);}
        if(!loaded){
            f=fopen(backupPath,"r");if(f){loaded=player.load(f);fclose(f);}
            if(loaded){remove(dataPath);saveData();}
        }
        if(!loaded){
            f=fopen(C3_ROOT "/stats.txt","r");
            if(f){
                int g=0,w=0,l=0,d=0;
                if(fscanf(f,"%d %d %d %d %d %d %d %d",&g,&w,&l,&d,&player.levelWins[0],&player.levelWins[1],&player.levelWins[2],&player.levelWins[3])==8&&
                   g>=0&&w>=0&&l>=0&&d>=0&&int64_t(w)+l+d==g){
                    player.games=g;player.wins=w;player.losses=l;player.draws=d;
                    if(fscanf(f,"%d %d %d %d",&player.levelPlayed[0],&player.levelPlayed[1],&player.levelPlayed[2],&player.levelPlayed[3])!=4)
                        player.levelPlayed=player.levelWins;
                    for(int i=0;i<4;i++){
                        player.levelWins[i]=std::max(0,player.levelWins[i]);
                        player.levelPlayed[i]=std::max(player.levelWins[i],player.levelPlayed[i]);
                    }
                }fclose(f);
            }
            f=fopen(C3_ROOT "/lastgame.txt","r");
            if(f){
                premium::Record r;r.name=player.name;r.date="Unknown";r.outcome=0;
                int x,y,p;chess::Game check;
                while(r.moves.size()<premium::PlayerData::maxPly&&fscanf(f,"%d %d %d",&x,&y,&p)==3&&check.play({x,y,p}))
                    r.moves.push_back({x,y,p});
                fclose(f);if(!r.moves.empty())player.history.push_back(std::move(r));
            }
            setupNeeded=!hadSettings||player.name=="Player";
        }
        migrateHistory();
    }
    void editProfile(){
        SwkbdState kb;swkbdInit(&kb,SWKBD_TYPE_NORMAL,2,31);swkbdSetInitialText(&kb,player.name.c_str());
        char name[32]{};
        if(R_SUCCEEDED(swkbdInputText(&kb,name,sizeof(name)))&&name[0]){
            for(char* p=name;*p;p++)if(*p=='\n'||*p=='\r')*p=' ';
            player.name=name;saveData();saveSettings();
        }
    }
    void firstSetup(){
        ensureDir();li.init(web.client);
        const auto palette=online::readLink(li.vault.root+"appearance.txt");
        art::applyPalette(palette=="classic"||(palette!="green"&&(li.enabled||!li.chosen)));
        if(palette.empty()&&li.chosen)settingsError|=!savePalette();

        if(online::readLink(li.vault.root+"welcome.txt")!="seen"&&!li.remember){
            openLi(lichess::Welcome);
            settingsError|=!online::writeLink(li.vault.root+"welcome.txt","seen");
        }



    }
    bool savePalette(){
        return online::writeLink(li.vault.root+"appearance.txt",art::cool?"classic":"green");
    }
    int screenSquare(int x,int y)const{return flipped?63-(y*8+x):y*8+x;}
    void go(int dest){
        trackActivity();
        bool was=clockRunning();
        if(was&&!((dest==1||dest==10)&&!replaying))
            clock.sync(game.current().side,false,timed());
        if(dest==15)drawClaim=playing&&result.empty()&&game.current().side==humanSide?game.claimLabel():"";
        page=dest;
        drag.cancel();
        if(dest!=1&&dest!=10){premove={};selected=-1;targets.clear();}
        if(!was&&clockRunning())clock.sync(game.current().side,true,timed());
        setting=0;
        if(was&&!clockRunning()){bot.reset();botStart=0;saveCurrent();}
    }
    void endGame(int outcome){
        premove={};
        if(!result.empty())return;
        result=outcome==1?"White wins":outcome==2?"Black wins":"Draw";
        clock.stop();bot.reset();botStart=0;
        if(recorded)return;
        selected=-1;targets.clear();drag.cancel();
        recorded=true;saveCurrent();refreshStats();saveSettings();
    }
    void flushAudioSettings(){
        if(!audioDirty)return;
        audioDirty=false;
        saveSettings();
    }
    void changeVolume(int value){
        value=std::clamp(value,0,100);
        if(audio.volume==value)return;
        audio.volume=value;audioDirty=true;audioSaveAt=osGetTime()+500;
    }
    void warnTime(const premium::ClockCore& timer,bool (&latched)[2]){
        if(!timer.runningSide)return;
        int i=timer.runningSide==1?0:1;
        if(timer.remaining[i]>10000){latched[i]=false;return;}
        if(timer.remaining[i]&&!latched[i]){
            latched[i]=true;
            audio.play(audio::Effect::Warning);
        }
    }
    void tickTable(){
        auto& tableView=table.controller.view;
        auto cursor=tableView.game.cursor;
        auto end=tableView.end;
        auto status=table.controller.status;
        table.tick(premium::Clock::now());
        if(status!=live::Status::Playing&&status!=live::Status::Waiting)return;
        if(tableView.end!=end){
            drag.cancel();
            if(tableView.end==live::End::Mate)audio.play(audio::Effect::Mate);
            else if(tableView.outcome==3)audio.play(audio::Effect::Draw);
        }else if(tableView.game.cursor==cursor+1){
            const auto& g=tableView.game;
            audio.play(audio::moveSound(g.positions[cursor],g.current()));
        }
        if(tableView.end==live::End::None)warnTime(tableView.clock,testWarned);
    }
    void flagFall(int loser){
        if(!loser||!result.empty())return;
        timedOut=true;
        int outcome=premium::timeoutOutcome(game.current(),loser);
        endGame(outcome);
        if(page==10){selected=-1;targets.clear();go(1);}
        audio.play(audio::resultSound(outcome,humanSide));
    }
    void systemPause(bool pause){
        if(systemPaused==pause)return;
        audio.suspend(pause);li.pause(pause);
        if(pause){premove={};li.premove={};drag.cancel();bot.reset();botStart=0;flushAudioSettings();}
        if(pause&&clockRunning()){
            trackActivity();
            int loser=clock.sync(game.current().side,false,timed());
            systemPaused=true;
            if(loser)flagFall(loser);
            else saveCurrent();
        }else{
            systemPaused=pause;
            activityLast=premium::Clock::now();
            if(clockRunning())clock.sync(game.current().side,true,timed());
        }
    }
    void clockTick(){
        trackActivity();
        if(pendingSave&&premium::Clock::now()>=retryAt&&saveCurrent()&&!result.empty())refreshStats();
        if(!playing||replaying)return;
        flagFall(clock.sync(game.current().side,clockRunning(),timed()));
        if(clockRunning()&&timed())warnTime(clock,warned);
    }
    void startGame(bool restart=false){
        premove={};
        trackActivity();if(playing&&!saveCurrent())return;
        bot.reset();botStart=0;result.clear();replaying=false;playing=true;recorded=false;timedOut=false;
        if(!restart)humanSide=colorChoice==2?(bot.random()%2?1:-1):(colorChoice==0?1:-1);
        flipped=humanSide==-1;
        if(!restart){gameLevel=bot.level;gameControl=control;}
        game=chess::Game{};inCheck=false;clockUndo.clear();undoFloor=0;clock.start(gameControl);
        currentMeta={};currentMeta.id=library.newId();currentMeta.source=premium::Source::Own;
        currentMeta.humanSide=humanSide;currentMeta.level=4+gameLevel;currentMeta.control=gameControl;
        auto tc=premium::controls[gameControl];
        currentMeta.timeControl=tc.minutes?std::to_string(tc.minutes*60)+(tc.increment?"+"+std::to_string(tc.increment):""):"-";
        currentMeta.white=humanSide==1?player.name:engine::profiles[gameLevel].name;
        currentMeta.black=humanSide==-1?player.name:engine::profiles[gameLevel].name;
        time_t t=time(nullptr);struct tm tm{};if(localtime_r(&t,&tm)){
            char date[16];strftime(date,sizeof(date),"%Y.%m.%d",&tm);currentMeta.date=date;
        }
        elapsed=0;activityLast=premium::Clock::now();
        selected=-1;targets.clear();animationStart=0;focus=humanSide==1?52:12;
        page=1;
        saveCurrent();
        activityLast=premium::Clock::now();
        warned[0]=warned[1]=false;
        clock.sync(1,true,timed());
        audio.play(audio::Effect::Start);
    }
    void afterMove(int side,uint64_t now){
        int loser=clock.syncAt(now,side,true,timed());
        if(loser){game.undo();flagFall(loser);return;}
        clockUndo.push_back(clock);
        clock.completeMove(now,side,timed());
        clock.stop();
        int st=game.status();
        inCheck=game.current().check(game.current().side);
        moveEffect();
        if(st){
            int outcome=st==1?(game.current().side==1?2:1):3;
            endGame(outcome);
            if(st==1)audio.play(audio::Effect::Mate,audio::resultSound(outcome,humanSide));
            else audio.play(audio::Effect::Draw);
        }
        else{
            audio.play(audio::moveSound(game.positions[game.cursor-1],game.current()));
            saveCurrent();
            clock.sync(game.current().side,clockRunning(),timed());
        }
    }
    void finishMove(int from,int to,int promotion){
        uint64_t now=premium::Clock::now();
        int side=game.current().side;
        if(game.play({from,to,promotion})){focus=to;selected=-1;targets.clear();afterMove(side,now);}
    }
    void choose(int sq){
        if(replaying||!playing||!result.empty())return;
        auto p=game.current();
        bool planning=p.side!=humanSide;
        if(planning){p.side=humanSide;p.ep=-1;premove={};}
        if(selected>=0&&std::any_of(targets.begin(),targets.end(),[&](chess::Move m){return m.to==sq;})){
            if(std::abs(p.board[selected])==chess::Pawn&&(sq/8==0||sq/8==7)){
                promotionFrom=selected;promotionTo=sq;promotionChoice=0;go(10);return;
            }
            if(planning){premove={selected,sq,chess::Queen};selected=-1;targets.clear();return;}
            finishMove(selected,sq,chess::Queen);return;
        }
        selected=sq!=selected&&p.board[sq]*p.side>0?sq:-1;
        if(selected>=0)targets=p.legal(selected);else targets.clear();
        focus=sq;
    }
    void undo(){
        premove={};
        if(!playing||recorded||!result.empty()||game.cursor<=undoFloor)return;
        size_t count=game.current().side==humanSide?2:1;
        count=std::min(count,game.cursor-undoFloor);
        if(game.cursor-count<clockUndo.size()){
            static_cast<premium::ClockCore&>(clock)=clockUndo[game.cursor-count];clock.runningSide=0;clock.expired=0;clock.last=premium::Clock::now();
        }
        game.undo(count);inCheck=game.current().check(game.current().side);clockUndo.resize(game.cursor);
        bot.reset();botStart=0;selected=-1;targets.clear();drag.cancel();animationStart=0;
        saveCurrent();
        if(clockRunning())clock.sync(game.current().side,true,timed());
    }
    void step(int d){
        if(!replaying)return;
        if(d<0&&replay.cursor)replay.cursor--;
        if(d>0&&replay.cursor<replay.moves.size())replay.cursor++;
        moveOffset=std::max(0,int(replay.cursor)-4);
    }
    void moveEffect(){
        if(!game.cursor)return;
        auto m=game.current().last;
        animationMove=m;animationPiece=game.current().board[m.to];animationStart=animations?osGetTime():0;
    }
    float animation()const{
        if(page!=1||replaying||!animations||!animationStart)return 1;
        u64 now=osGetTime();return now>=animationStart?std::min(1.f,float(now-animationStart)/float(art::moveMs)):1;
    }
    void updateBot(){
        if(!clockRunning()||page!=1||game.current().side==humanSide)return;
        u64 now=premium::Clock::now();
        int side=game.current().side;
        uint64_t remaining=timed()?clock.remaining[side==1?0:1]:0;
        if(!botStart){
            if(game.claimable()){endGame(3);audio.play(audio::Effect::Draw);return;}
            botStart=now;botDelay=95+bot.random()%51;
            if(timed())botDelay=std::min<uint64_t>(botDelay,remaining/40);
        }
        // Give quick book replies enough room for the previous animation.
        if(animations&&(!timed()||remaining>5000)&&animation()<1)return;
        if(now-botStart<botDelay)return;
        int configuredLevel=bot.level;
        bot.level=gameLevel;
        bool moved=bot.tick(game,remaining);
        bot.level=configuredLevel;
        if(moved){
            auto planned=premove;premove={};selected=-1;targets.clear();drag.cancel();
            botStart=0;afterMove(side,premium::Clock::now());
            if(planned.from>=0&&result.empty()&&game.current().side==humanSide&&tactics::legal(game.current(),planned))
                finishMove(planned.from,planned.to,planned.promotion);
        }
    }
    bool prepareLibraryGame(bool resume,bool showList=false){
        chess::Position p;int half=0,full=1;std::string error;
        if(!chess::parseFen(chosen.meta.fen,p,half,full,error)){saveError=true;return false;}
        if(resume&&(!chosen.meta.active||chosen.meta.source!=premium::Source::Own))return false;
        if(resume&&playing&&!saveCurrent())return false;
        replay.reset(p,full);replayLoadIndex=0;replayLoadFailed=false;resumeLoading=resume;
        replayDestination=showList?9:1;replaying=true;reviewLive=false;replayAuto=false;
        selected=-1;flipped=false;page=19;return true;
    }
    void continueLibraryGame(){
        auto m=chosen.meta;
        game=std::move(replay);replay=chess::Game{};
        inCheck=game.current().check(game.current().side);
        playing=true;recorded=false;replaying=false;resumeLoading=false;timedOut=false;result.clear();
        currentMeta=m;humanSide=m.humanSide;gameLevel=std::clamp(m.level>=4?m.level-4:m.level,0,7);
        warned[0]=warned[1]=false;
        gameControl=std::clamp(m.control,0,premium::controlCount-1);
        flipped=humanSide==-1;elapsed=m.duration;activityLast=premium::Clock::now();
        clock.start(gameControl);clock.remaining[0]=m.remaining[0];clock.remaining[1]=m.remaining[1];
        bool haveClocks=chosen.clocks.size()==game.cursor;
        undoFloor=haveClocks?0:game.cursor;clockUndo.assign(game.cursor,premium::ClockCore{});
        if(haveClocks)for(size_t i=0;i<game.cursor;i++){
            clockUndo[i].remaining[0]=chosen.clocks[i][0];clockUndo[i].remaining[1]=chosen.clocks[i][1];
            clockUndo[i].increment=clock.increment;
        }
        bot.reset();botStart=0;selected=-1;targets.clear();page=1;
        focus=humanSide==1?52:12;clock.sync(game.current().side,true,timed());
    }
    void openLiveReview(){
        if(!game.cursor)return;
        clock.sync(game.current().side,false,timed());
        bot.reset();botStart=0;
        replay=game;replaying=true;reviewLive=true;replayAuto=false;selected=-1;step(-1);
    }
    void closeReplay(){
        replaying=false;
        if(reviewLive){
            reviewLive=false;page=1;
            if(clockRunning())clock.sync(game.current().side,true,timed());
            replay=chess::Game{};
        }else{
            flipped=playing?humanSide==-1:false;
            if(liReplay){page=lichess::Session::page;liReplay=false;}else page=nav==5?online::Actions:nav==6?21:16;
            resumeLoading=false;replay=chess::Game{};
        }
    }
    void updateReplay(){
        if(page==19&&previewLoading){
            for(int n=0;n<4&&previewIndex<chosen.moves.size();n++){
                auto m=chosen.moves[previewIndex];auto legal=detailPosition.legal(m.from);
                if(std::none_of(legal.begin(),legal.end(),[&](chess::Move x){return x.to==m.to;})){
                    previewLoading=false;notice="Invalid stored move";go(26);return;
                }
                detailPosition.apply(m);previewIndex++;
            }
            if(previewIndex==chosen.moves.size()){previewLoading=false;page=16;}
            return;
        }
        if(page==19&&replaying&&!replayLoadFailed){
            const auto& moves=chosen.moves;
            for(int n=0;n<2&&replayLoadIndex<moves.size();n++){
                if(!replay.play(moves[replayLoadIndex])){replayLoadFailed=true;return;}
                replayLoadIndex++;
            }
            if(replayLoadIndex==moves.size()){
                if(resumeLoading){continueLibraryGame();return;}
                replay.cursor=0;page=replayDestination;moveOffset=0;
                if(nav==6)trainer.openAnalysis(*this);
            }
            return;
        }
        if(!replaying||page!=1||!replayAuto)return;
        uint64_t now=premium::Clock::now();
        if(now>=replayNext){step(1);replayNext=now+650;if(replay.cursor==replay.moves.size())replayAuto=false;}
    }
    void trainingStep();
    void practiceInput(u32 down,u32 keys,touchPosition t);
    void openHub(int n){nav=n;menu=0;historyOffset=0;go(0);}
    hub::Items cards()const{if(li.enabled&&nav==hub::Extras)return hub::lichessMore;
        if(li.enabled&&nav==hub::Training)return hub::lichessLearn;
        return hub::items(nav,playing);}
    void openLibrary(premium::Filter choice,int parent=0){
        filter=choice;libraryParent=parent;loadLibraryPage();go(21);
    }
    void hubSelect(int i){
        using namespace ui;
        if(i<0||i>=cards().count)return;
        switch(cards().data[i].action){
            case Computer:if(li.enabled)openService(services::Bots);else openHub(hub::PlaySetup);break;
            case Resume:go(1);break;



            case Appearance:openHub(hub::AppearancePage);break;
            case Palette:art::applyPalette(!art::cool);settingsError=!savePalette();break;
            case WatchHub:openService(services::Channels);break;
            case ExploreHub:openService(services::Explore);break;
            case Endings:openService(services::Endings);break;
            case Live:
            case Public:if(li.enabled)openLi(lichess::Lobby);



                break;
            case Library:openHub(hub::Games);openLibrary(premium::Filter::All);break;
            case ThinkTime:bot.extended=!bot.extended;saveSettings();break;
            case Level:go(6);setting=bot.level;break;
            case Side:go(7);setting=colorChoice;break;
            case Time:go(13);setting=control;break;
            case Start:startGame();break;
            case Edit:editProfile();break;
            case Results:go(18);break;
            case Progress:go(training::Statistics);break;
            case OpenPuzzles:practice.init("romfs:/puzzles.bin",C3_ROOT "/");go(tactics::Options);break;
            case PickLevel:trainer.level=(trainer.level+1)%4;break;
            case OpenBook:trainer.openList(*this,true);break;
            case Review:openLibrary(premium::Filter::Completed);break;
            case Filters:go(27);break;
            case Import:filter=premium::Filter::All;libraryParent=0;loadLibraryPage();
                browserPath="sdmc:/";browserLoad();go(23);break;
            case Personal:openHub(hub::ProfilePage);break;
            case Prefs:openHub(hub::SettingsPage);break;
            case Sound:go(14);break;
            case Board:go(5);break;
            case Storage:go(28);break;
            case Archive:case Lookup:case Linked:case Refresh:{
                if(li.enabled){openLi(lichess::Lobby);if(li.connected())li.list(li.me.name);else li.notice=en::msg_find_players_and_view_games;break;}





                break;
            }
            case About:about=nav==hub::Extras;go(Info);break;
            case Lab:openHub(hub::TestSetup);break;
            case LocalTime:table.control=table.control%(premium::controlCount-1)+1;break;
            case LocalStart:
                if(trainer.analyzer.busy()||web.client.busy())return;
                trainer.reviewQueued=false;bot.reset();botStart=0;
                table.start(premium::Clock::now());testWarned[0]=testWarned[1]=false;
                go(Table);audio.play(audio::Effect::Start);break;
        }
    }
    std::string drawClaim;
    void pauseSelect(int i){
        if(i==6&&!drawClaim.empty()&&game.current().side==humanSide&&result.empty()&&!game.claimLabel().empty()){
            go(1);endGame(3);audio.play(audio::Effect::Draw);return;
        }
        if(i==0)go(1);
        if(i==1){
            if(!result.empty())openLibrary(premium::Filter::All);
            else{go(1);undo();}
        }
        if(i==2){openHub(1);}
        if(i==3)go(ConfirmRestart);
        if(i==4)openHub(0);
        if(i==5)openHub(4);
    }
    void input(u32 down,u32 repeat,touchPosition t,bool touchHeld=false){
        if((page==lichess::Session::page&&li.finalBoardUntil)||(page==Table&&table.resultAt))return;
        if(li.restricted()&&page!=lichess::Session::page){
            if(down){openLi(lichess::Lobby);if(li.connected()&&!li.busy())li.refresh();else if(!li.busy())li.newQR();}
            return;
        }
        if(pointer(down,repeat,t,touchHeld))return;
        u32 k=down|repeat;bool touch=(down&KEY_TOUCH)!=0;
        auto hit=[&](ui::Box b){return touch&&b.contains(t.px,t.py);};
        auto pick=[&](int count,int& index){
            if(!touch)return;
            for(int i=0;i<count;i++)if(hit(ui::entry(page,i))){index=i;down|=KEY_A;return;}
        };
        if(page==training::Analysis&&!trainer.showLegend&&li.enabled&&trainer.allowed(*this)){
            if((down&KEY_Y)||hit({191,181,117,30})){
                trainer.reviewQueued=false;trainer.analyzer.cancel();
                openService(services::Explore);svc.fromReview=true;svc.game=replay;svc.source=1;
                svc.flipped=flipped;svc.due=lichess::nowMs()+250;return;
            }
            if(liReplay&&(down&(KEY_UP|KEY_DOWN))){
                for(const auto& archive:li.history){
                    if(lichess::localId(archive.id)!=chosen.meta.id||archive.analysis.size()!=replay.moves.size())continue;
                    int dir=down&KEY_UP?-1:1;
                    for(int i=int(replay.cursor)-1+dir;i>=0&&i<int(archive.analysis.size());i+=dir){
                        if(archive.analysis[i].verdict.empty())continue;
                        replay.cursor=size_t(i+1);moveOffset=std::max(0,i-3);
                        trainer.analyzer.cancel();trainer.reviewQueued=true;break;
                    }
                    break;
                }
                return;
            }
        }
        if(page==services::page){serviceInput(down,k,t);return;}
        if(page==lichess::Session::page){liInput(down,k,t);return;}
        if(page==Table){
            if(table.input(down,k,t,premium::Clock::now(),library))openHub(hub::TestSetup);
            return;
        }
        if(page==Info){
            if((down&(KEY_A|KEY_B))||(touch&&ui::cancel.contains(t.px,t.py)))go(0);
            return;
        }
        if(page==ConfirmRestart){
            if(down&KEY_B){go(15);return;}
            if(k&(KEY_UP|KEY_DOWN))setting=1-setting;
            for(int i=0;i<2;++i)if(touch&&ui::option(i+1).contains(t.px,t.py)){setting=i;down|=KEY_A;}
            if(down&KEY_A){if(setting)startGame(true);else go(15);}
            return;
        }
        if(page>=tactics::Options||(page==0&&nav==hub::Puzzles)){practiceInput(down,k,t);return;}
        if(page>=training::PuzzleList){trainer.input(*this,down,k,t);return;}



        if(page==1){
            if(replaying){
                if(down&(KEY_B|KEY_START)){replayAuto=false;closeReplay();return;}
                if(trainer.allowed(*this)&&((down&KEY_Y)||(hit(ui::sideButton(7))))){
                    trainer.openAnalysis(*this);return;
                }
                if(k&KEY_LEFT||k&KEY_L){replayAuto=false;step(-1);}
                if(k&KEY_RIGHT||k&KEY_R){replayAuto=false;step(1);}
                if(k&KEY_UP){replayAuto=false;replay.cursor=0;moveOffset=0;}
                if(k&KEY_DOWN){replayAuto=false;replay.cursor=replay.moves.size();moveOffset=std::max(0,int(replay.cursor)-7);}
                if(down&KEY_X){replayAuto=false;moveOffset=std::max(0,int(replay.cursor)-4);page=9;return;}
                if(down&KEY_A){if(replay.cursor==replay.moves.size())replay.cursor=0;
                    replayAuto=!replayAuto;replayNext=premium::Clock::now()+650;}
                if(hit(ui::sideButton(0))){replayAuto=false;closeReplay();}
                else if(hit(ui::sideButton(1))){replayAuto=false;step(-1);}
                else if(hit(ui::sideButton(2))){replayAuto=false;step(1);}
                else if(hit(ui::sideButton(3))){replayAuto=!replayAuto;replayNext=premium::Clock::now()+650;}
                else if(hit(ui::sideButton(4))){replayAuto=false;replay.cursor=0;moveOffset=0;}
                else if(hit(ui::sideButton(5))){replayAuto=false;replay.cursor=replay.moves.size();moveOffset=std::max(0,int(replay.cursor)-7);}
                else if(hit(ui::sideButton(6))){replayAuto=false;page=9;}
                return;
            }
            if(down&KEY_START){go(15);return;}
            if((down&KEY_B)&&premove.from>=0){premove={};return;}
            if(down&KEY_B){openHub(0);return;}
            if(k&KEY_L){openLiveReview();return;}
            if(down&KEY_X){if(result.empty())undo();else openHub(hub::Home);return;}
            int v=flipped?63-focus:focus,x=v%8,y=v/8;
            if(k&KEY_LEFT)x=std::max(0,x-1);
            if(k&KEY_RIGHT)x=std::min(7,x+1);
            if(k&KEY_UP)y=std::max(0,y-1);
            if(k&KEY_DOWN)y=std::min(7,y+1);
            focus=screenSquare(x,y);
            if((down&KEY_A)&&!touch)choose(focus);
            if(touch){
                if(ui::board.contains(t.px,t.py))choose(screenSquare((t.px-ui::board.x)/ui::touchSize,(t.py-ui::board.y)/ui::touchSize));
                else if(hit(ui::sideButton(0))){go(15);return;}
                else if(hit(ui::sideButton(1))){openLiveReview();return;}
                else if(hit(ui::sideButton(3))){if(result.empty())undo();else openHub(0);}
            }
            return;
        }
        if(page==10){
            if(down&KEY_START){go(15);selected=-1;targets.clear();return;}
            if((down&KEY_B)||(touch&&ui::footer.contains(t.px,t.py))){go(1);selected=-1;targets.clear();return;}
            if(k&(KEY_UP|KEY_LEFT))promotionChoice=(promotionChoice+3)%4;
            if(k&(KEY_DOWN|KEY_RIGHT))promotionChoice=(promotionChoice+1)%4;
            for(int i=0;i<4;i++)if(hit(ui::promotion(i))){promotionChoice=i;down|=KEY_A;}
            if(down&KEY_A){const int pieces[]={chess::Queen,chess::Rook,chess::Bishop,chess::Knight};
                if(game.current().side!=humanSide){premove={promotionFrom,promotionTo,pieces[promotionChoice]};selected=-1;targets.clear();}
                else finishMove(promotionFrom,promotionTo,pieces[promotionChoice]);
                go(1);}
            return;
        }
        if(page==0){
            if(down&KEY_START){if(playing&&result.empty())go(1);else openHub(0);return;}
            if((down&KEY_B)||(touch&&hub::root(nav)!=nav&&ui::back.contains(t.px,t.py))){
                if(nav==hub::Online)openHub(onlineParent);
                else if(hub::root(nav)!=nav)openHub(hub::parent(nav));
                else if(nav)openHub(0);else if(playing)go(1);
                return;
            }
            if(down&(KEY_L|KEY_R|KEY_LEFT|KEY_RIGHT)){
                int delta=(down&(KEY_L|KEY_LEFT))?hub::count-1:1;
                openHub(hub::order[(hub::slot(nav)+delta)%hub::count]);return;
            }
            if(nav==hub::Training&&li.enabled&&((down&KEY_X)||hit({175,0,145,32}))){openService(services::Studies);return;}
            int count=cards().count;
            if(touch){
                for(int i=0;i<hub::count;i++)if(ui::tab(i).contains(t.px,t.py)){openHub(hub::order[i]);return;}
                for(int i=0;i<count;i++)if(ui::card(i,count).contains(t.px,t.py)){menu=i;hubSelect(i);return;}
                return;
            }
            if(k&KEY_UP)menu=(menu+count-1)%count;
            if(k&KEY_DOWN)menu=(menu+1)%count;
            if(down&KEY_A)hubSelect(menu);
            return;
        }
        if(page==15){
            if(down&(KEY_B|KEY_START)){go(1);return;}
            int rows=drawClaim.empty()?6:7;
            if(k&KEY_UP)setting=(setting+rows-1)%rows;
            if(k&KEY_DOWN)setting=(setting+1)%rows;
            pick(rows,setting);
            if(down&KEY_A)pauseSelect(setting);
            return;
        }
        if(page==21){
            if((down&KEY_B)||hit(ui::libraryBar(0))){
                if(nav==6){openHub(6);menu=1;}
                else if(libraryParent==27){go(27);setting=int(filter)-1;}
                else openHub(hub::Games);
                return;
            }
            if((down&KEY_L)||hit(ui::libraryBar(1))){libraryTurn(true);return;}
            if((down&KEY_R)||hit(ui::libraryBar(2))){libraryTurn(false);return;}
            if(nav!=6&&((down&KEY_X)||hit(ui::libraryBar(3)))){browserPath="sdmc:/";browserLoad();go(23);return;}
            if(!entries.empty()){
                if(k&KEY_UP)libraryIndex=(libraryIndex+int(entries.size())-1)%int(entries.size());
                if(k&KEY_DOWN)libraryIndex=(libraryIndex+1)%int(entries.size());
                pick(int(entries.size()),libraryIndex);
                if(down&KEY_A){if(library.load(entries[libraryIndex].id,chosen)){
                        if(nav==6){
                            if(!prepareLibraryGame(false)){notice="Cannot read game";go(26);}
                        }else{detailAction=0;loadDetail();}
                    }
                    else{notice="Cannot read game";go(26);}}
            }return;
        }
        if(page==27||page==28){
            int count=page==27?5:2;
            if((down&KEY_B)||(touch&&t.py>=216)){go(0);return;}
            if(k&KEY_UP)setting=(setting+count-1)%count;
            if(k&KEY_DOWN)setting=(setting+1)%count;
            pick(count,setting);
            if(down&KEY_A){
                if(page==27)openLibrary(static_cast<premium::Filter>(setting+1),27);
                else if(!setting)editProfile();
                else{saveData();saveSettings();go(0);}
            }
            return;
        }
        if(page==16){
            if((down&KEY_B)||(touch&&t.py>=216)){go(21);return;}
            if(k&(KEY_UP|KEY_DOWN))setting=1-setting;
            pick(2,setting);
            if(down&KEY_A){if(setting==0)prepareLibraryGame(false,true);else{detailAction=0;go(22);}}
            return;
        }
        if(page==22){
            if((down&KEY_B)||(touch&&t.py>=216)){go(16);return;}
            if(k&KEY_UP)detailAction=(detailAction+3)%4;
            if(k&KEY_DOWN)detailAction=(detailAction+1)%4;
            pick(4,detailAction);
            if(down&KEY_A){
                if(detailAction==0)prepareLibraryGame(false);
                if(detailAction==1&&chosen.meta.active)prepareLibraryGame(true);
                if(detailAction==2)exportChosen();
                if(detailAction==3)go(25);
            }
            return;
        }
        if(page==25){
            if((down&KEY_B)||(touch&&t.py>=216)){go(22);return;}
            if(down&KEY_A||(hit({12,130,296,44}))){
                bool ok=library.erase(chosen.meta.id);
                if(ok&&playing&&currentMeta.id==chosen.meta.id){
                    playing=false;result.clear();bot.reset();clock.stop();currentMeta={};pendingSave=false;saveError=false;
                }
                refreshStats();loadLibraryPage();notice=ok?"Game deleted":"Delete failed";go(26);
            }return;
        }
        if(page==23){
            if((down&KEY_B)||(touch&&t.py>=216&&t.px<80)){go(21);return;}
            if((down&KEY_L)||(touch&&t.py>=216&&t.px>=80&&t.px<150)){browserTurn(true);return;}
            if((down&KEY_R)||(touch&&t.py>=216&&t.px>=150&&t.px<220)){browserTurn(false);return;}
            if((down&KEY_X)||(touch&&((t.py>=45&&t.py<70)||(t.py>=216&&t.px>=220)))){browserUp();return;}
            if(!files.empty()){
                if(k&KEY_UP)fileIndex=(fileIndex+int(files.size())-1)%int(files.size());
                if(k&KEY_DOWN)fileIndex=(fileIndex+1)%int(files.size());
                if(touch&&t.px>=12&&t.px<308&&t.py>=80&&t.py<208){
                    int i=(t.py-80)/32;if(i<int(files.size())){fileIndex=i;down|=KEY_A;}}
                if(down&KEY_A){
                    auto f=files[fileIndex];std::string path=browserPath+(browserPath.back()=='/'?"":"/")+f.name;
                    if(f.directory){if(path.size()<512){browserPath=path;browserLoad();}}
                    else startImport(path);
                }
            }return;
        }
        if(page==24){
            if((down&KEY_B)||(touch&&t.py>=216)){
                if(importStage){notice=importStage==1?"Validation cancelled":"Import cancelled; "+std::to_string(importCount)+" saved";stopImport();return;}
                go(21);loadLibraryPage();return;
            }return;
        }
        if(page==26){
            if((down&(KEY_A|KEY_B))||(touch&&t.py>=216)){
                if(liReplay){liReplay=false;go(lichess::Session::page);}else if(nav==5)go(online::Actions);
                else{go(21);loadLibraryPage();}
            }return;
        }
        if(page==19){
            if((down&KEY_B)||(touch&&t.py>=216&&t.px<155)){
                if(previewLoading){previewLoading=false;page=21;return;}
                closeReplay();
            }
            return;
        }
        if(page==9){
            if((down&KEY_B)||(touch&&t.py>=216&&t.px<105)){page=1;return;}
            int max=std::max(0,int(replay.moves.size())-7);
            if(k&KEY_UP)moveOffset=std::max(0,moveOffset-1);
            if(k&KEY_DOWN)moveOffset=std::min(max,moveOffset+1);
            if(touch&&t.py>=70&&t.py<210){
                size_t n=size_t(moveOffset+(t.py-70)/20);
                if(n<replay.moves.size()){replay.cursor=n+1;page=1;return;}
            }
            if(touch&&t.py>=216&&t.px>=205)
                moveOffset=std::clamp(moveOffset+(t.px<257?-7:7),0,max);
            if((down&KEY_A)||(touch&&t.py>=216&&t.px>=110&&t.px<200)){page=1;replayAuto=false;}
            return;
        }
        if(page==6){
            if((down&KEY_B)||hit(ui::back)){go(0);return;}
            if(k&KEY_UP)setting=(setting+6)%8;
            if(k&KEY_DOWN)setting=(setting+2)%8;
            if(k&(KEY_LEFT|KEY_RIGHT))setting^=1;
            for(int i=0;i<8;i++)if(hit(ui::botCard(i))){setting=i;return;}
            if((down&KEY_A)||hit(ui::chooseBot)){
                bot.level=setting;saveSettings();go(0);
            }
            return;
        }
        if((down&KEY_B)||(hit(ui::footer))){
            flushAudioSettings();go(0);return;
        }
        if(page==7||page==13){
            int count=page==7?3:premium::controlCount;
            if(page==13){
                if(k&KEY_LEFT)setting=(setting+count-1)%count;
                if(k&KEY_RIGHT)setting=(setting+1)%count;
                if(k&KEY_UP)setting=(setting+count-2)%count;
                if(k&KEY_DOWN)setting=(setting+2)%count;
            }else{
                if(k&KEY_UP)setting=(setting+count-1)%count;
                if(k&KEY_DOWN)setting=(setting+1)%count;
            }
            pick(count,setting);
            if(down&KEY_A){
                if(page==7)colorChoice=setting;
                else control=setting;
                saveSettings();go(0);
            }
        }else if(page==14){
            constexpr int rows=6;
            if(k&KEY_UP)setting=(setting+rows-1)%rows;
            if(k&KEY_DOWN)setting=(setting+1)%rows;
            if(setting==1){
                if(k&KEY_LEFT)changeVolume(audio.volume-1);
                if(k&KEY_RIGHT)changeVolume(audio.volume+1);
                if(down&KEY_L)changeVolume(audio.volume-10);
                if(down&KEY_R)changeVolume(audio.volume+10);
            }
            if(hit(ui::volumeTouch)){
                setting=1;
                changeVolume(((t.px-ui::volumeTouch.x)*100+(ui::volumeTouch.w-1)/2)/(ui::volumeTouch.w-1));
                return;
            }
            if(touch)for(int i=0;i<rows;i++){
                if(hit(ui::soundRow(i))){setting=i;down|=KEY_A;break;}
            }
            if(down&KEY_A){
                switch(setting){
                    case 0:audio.enabled=!audio.enabled;break;
                    case 1:return;
                    case 2:audio.chessSounds=!audio.chessSounds;break;
                    case 3:audio.menu=!audio.menu;break;
                    case 4:audio.warnings=!audio.warnings;break;
                    case 5:audio.play(audio::Effect::Test);return;
                }
                audioDirty=true;flushAudioSettings();
            }
        }else if(page==5){
            if(k&KEY_UP)setting=(setting+3)%4;
            if(k&KEY_DOWN)setting=(setting+1)%4;
            pick(4,setting);
            if(down&KEY_A){if(setting==0)coords=!coords;if(setting==1)hints=!hints;
                if(setting==2)flipped=!flipped;
                if(setting==3)theme=1-theme;
                saveSettings();}
        }else if(page==18&&down&KEY_A)go(0);
    }
};

#define CHESS_BOARD_FIXTURES
#define CHESS_QA
#include "../source/main.cpp"
int main(){
    if(R_FAILED(romfsInit()))return 2;
    gfxInitDefault();C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);C2D_Prepare();
    art::initPieces(atlasData,sizeof(atlasData));
    auto top=C2D_CreateScreenTarget(GFX_TOP,GFX_LEFT);
    auto bot=C2D_CreateScreenTarget(GFX_BOTTOM,GFX_LEFT);
    tb=C2D_TextBufNew(8192);
    auto storage=std::make_unique<App>();App& a=*storage;
    const std::string root=C3_ROOT;
    mkdir("sdmc:/3ds",0777);mkdir("sdmc:/3ds/Chess3DS",0777);mkdir(root.c_str(),0777);
    a.library.root=root;a.library.erase(lichess::localId("Test1234"));a.player.name="Player";a.audio.init();
    FILE* log=fopen((root+"/results.txt").c_str(),"w");
    if(!log)return 1;
    auto check=[&](bool ok,const char* name){fprintf(log,"%s %s\n",ok?"PASS":"FAIL",name);fflush(log);};
    // Measure the actual end event in the mixer while the final board is visible.
    auto checkEndSound=[&](auto finish,const char* name){
        a.audio.suspend(true);
        a.audio.suspend(false);
        for(int i=0;i<5;i++)gspWaitForVBlank();
        std::vector<int16_t> pcm(2*160*160);
        ndspWaveBuf capture{};
        capture.data_pcm16=pcm.data();
        capture.nsamples=pcm.size()/2;
        if(a.audio.ready)ndspSetCapture(&capture);
        finish();
        const bool triggered=!a.audio.idle();
        for(int i=0;i<24;i++){a.audio.update();gspWaitForVBlank();}
        if(a.audio.ready)ndspSetCapture(nullptr);
        const auto loud=std::count_if(pcm.begin(),pcm.end(),[](int sample){return std::abs(sample)>100;});
        check(triggered&&loud>32,name);
    };
    bool icons=ui::loadIcons();
    check(ui::loadReviewIcons(),"Review badges loaded");
    for(int r=0;r<3;r++)for(int i=0;i<ui::Count;i++){
        auto v=ui::region[r][i];icons=icons&&v.width==16+8*r&&v.height==v.width&&v.left>=0&&v.right<=1&&v.top<=1&&v.bottom>=0;
    }
    check(icons&&art::pieceSheet,"Pieces and all icon regions");
    auto snap=[&](const std::string& id){
        auto startTick=svcGetSystemTick();
        for(int i=0;i<5;i++){
            aptMainLoop();C2D_TextBufClear(tb);C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
            C2D_TargetClear(top,rgb(bg));C2D_SceneBegin(top);topScreen(a);
            C2D_TargetClear(bot,rgb(bg));C2D_SceneBegin(bot);drawTouch(a);
            C3D_FrameEnd(0);
        }
        C3D_FrameSync();
        fprintf(log,"FRAME %s %llu us/paired frame free linear %lu bytes\n",id.c_str(),
            (unsigned long long)((svcGetSystemTick()-startTick)*200000/SYSCLOCK_ARM11), (unsigned long)linearSpaceFree());
        FILE* file=fopen((root+"/"+id+".bgr").c_str(),"wb");
        if(!file)return;
        for(auto screen:{GFX_TOP,GFX_BOTTOM}){
            u16 w=0,h=0;auto pixels=gfxGetFramebuffer(screen,GFX_LEFT,&w,&h);
            size_t bytes=w*h*3;GSPGPU_InvalidateDataCache(pixels,bytes);
            std::vector<u8> copy(pixels,pixels+bytes);fwrite(copy.data(),1,bytes,file);
        }
        fclose(file);
    };
    auto key=[&](u32 k){a.input(k,0,{});};
    auto tap=[&](ui::Box b){touchPosition t{};t.px=b.x+b.w/2;t.py=b.y+b.h/2;a.input(KEY_TOUCH,0,t);};

    using namespace lichess;
    auto& l=a.li;
    l.vault.root=root+"/";
    l.request.simulate=l.stream.simulate=true;
    l.vault.forget();remove((root+"/provider.txt").c_str());
    remove((root+"/live.lock").c_str());
    for(auto file:{"appearance.txt","welcome.txt","live.lock.bak","provider.txt.bak"})remove((root+"/"+file).c_str());
    mkdir(C3_OTHER_ROOT,0777);
    online::writeLink(C3_OTHER_ROOT "/live.lock","active");
    {Session sibling;sibling.vault.root=l.vault.root;sibling.init(a.web.client);
     check(sibling.peerLock&&sibling.restricted(),"Other edition lock blocks assistance without copying account");}
    online::writeLink(C3_OTHER_ROOT "/live.lock","");
    auto switchBlocked=[](Session& s){

        return s.enabled&&s.restricted();



    };
    a.firstSetup();

    check(l.chosen&&l.enabled&&l.screen==Welcome&&online::readLink(root+"/provider.txt").empty(),"Lichess direct onboarding");




    snap("welcome");
    tap(lineBox(1,2));check(a.page==0&&a.nav==hub::Home,"Skip login");snap("home");
    a.openHub(hub::SettingsPage);snap("settings");
    tap(ui::card(1,a.cards().count));check(a.nav==hub::AppearancePage,"Open appearance");
    tap(ui::card(0,2));snap("appearance");
    check(!art::cool&&online::readLink(root+"/appearance.txt")=="green","Save Green by touch");
    a.openHub(hub::Home);art::applyPalette(true);a.firstSetup();
    check(a.page==0&&l.enabled&&!art::cool,"Restart preserves theme and skips setup");
    snap("green");







    a.openHub(hub::AppearancePage);key(KEY_A);check(art::cool,"Switch to Classic with A");
    key(KEY_B);check(a.nav==hub::SettingsPage,"Back to Settings");
    a.openHub(hub::TestSetup);a.hubSelect(1);snap("pass-play");
    {
        auto& table=a.table;
        auto t=premium::Clock::now();
        for(const auto move:{chess::Move{53,45},{12,28},{54,38}}){
            check(table.controller.submit(table.provider,move,++t),"Local move before mate");
            table.tick(t);
        }
        checkEndSound([&]{
            t=premium::Clock::now();
            check(table.controller.submit(table.provider,{3,39},t),"Local mating move");
            a.tickTable();
        },"Local mate triggers audio immediately during board hold");
        check(table.resultAt>=t+1500,"Local timer starts when the move is applied");
        t=table.resultAt-1500;
        check(table.controller.view.end==live::End::Mate&&table.mode==live::Board&&
              !table.controller.view.clock.runningSide&&table.resultAt==t+1500,"Local mate immediately stops clock and keeps board");
        key(KEY_B);tap(ui::localMenu);table.tick(t+1499);
        check(a.page==App::Table&&table.mode==live::Board,"Local result ignores early touch and B");
        snap("local-final");
        table.tick(t+1500);
        check(table.mode==live::Result&&!table.resultAt,"Local result at 1500 ms");
        table.start(t+2000);table.provider.finish(live::End::Aborted,0);table.tick(t+2000);
        check(table.mode==live::Result&&!table.resultAt,"Aborted table skips pause");
    }
    a.openHub(hub::PlaySetup);snap("computer-setup");
    a.openHub(hub::Home);tap(ui::card(1,a.cards().count));check(a.page==Session::page&&l.screen==Lobby,"Touch online lobby");
    tap(lineBox(0,3));snap("token");key(KEY_B);
    check(challenge("dBjftJeZ4CVP-mB92K27uhbUJU1p1r_wW1gFWFOEjXk")=="E9Melhoa2OwvFrEMTJguCHaoeK1t8URWbuGJSstw-cM","PKCE RFC7636 vector");
    auto address=string("https://example.invalid/callback/");
    check(l.oauth.begin("http://example.invalid/",5).empty(),"Reject insecure callback");
    auto auth=l.oauth.begin(address,5);
    check(!auth.empty()&&auth.find("S256")!=string::npos&&auth.find(l.oauth.verifier)==string::npos,"PS random + PKCE, verifier not exposed");
    if(!auth.empty()){
        l.show(Login);l.notice="Scan with your phone";l.qr.make(auth);snap("oauth");
        string code="C3L1:"+l.oauth.state+":test-only-authcode";
        check(l.oauth.consume("C3L1:wrong:test-only-authcode",10).empty(),"Bad state rejected");
        Matrix test;test.make(code);auto qr=quirc_new();quirc_resize(qr,320,240);
        std::vector<u8> pixels(320*240*2,255);
        for(int y=0;y<test.size*4;y++)for(int x=0;x<test.size*4;x++)
            if(test.dark(x/4,y/4))pixels[((y+30)*320+x+70)*2]=0;
        auto decoded=decodeFrame(qr,pixels.data());quirc_destroy(qr);
        check(decoded==code,"QR encoder + quirc synthetic camera roundtrip");
        check(!l.oauth.consume(decoded,15).empty()&&l.oauth.consume(decoded,16).empty(),"Code consumed once");
        l.oauth.begin(address,1);code="C3L1:"+l.oauth.state+":test-only-authcode";
        check(l.oauth.consume(code,300001).empty(),"Expired authorization rejected");
        l.oauth.begin(address,100);l.oauth.cancel();check(!l.oauth.valid(101),"Cancelled authorization");
    }
    const string fake(32,'z'),pin(32,'5');
    string plain=fake,blob;
    bool ok=Vault::crypt(true,plain,blob,pin);string decoded;
    check(ok&&Vault::crypt(false,decoded,blob,pin)&&decoded==fake,"Encrypted SD transfer");
    if(!blob.empty())blob.back()^=1;
    check(!Vault::crypt(false,decoded,blob,pin),"Modified envelope rejected");
    bool persist=l.vault.save(fake);
    check(persist&&l.vault.load()==fake&&readSmall(root+"/lichess.vault").find(fake)==string::npos,"Encrypted console vault");
    if(persist){
        string path=root+"/lichess.vault";
        check(rename(path.c_str(),(path+".bak").c_str())==0&&l.vault.stored()&&l.vault.load()==fake,"Interrupted vault update recovers backup");
        check(l.vault.save(fake)&&l.vault.load()==fake,"Vault update after interruption");
    }
    l.vault.forget();l.show(Lobby);
    Ms now=nowMs();
    auto tick=[&](){now=std::max(now+1,nowMs());l.pump(a,now);};
    auto reply=[&](string body,long status=200){l.request.body=body;l.request.code=status;if(status!=200)l.request.error="Rejected";tick();};
    auto incoming=[&](string body){l.stream.push(std::move(body));tick();};
    check(!l.login("x\ry")&&l.login(fake)&&l.request.path=="/api/account","Local auth dispatch and reject control data");
    reply("{}",401);check(!l.connected()&&l.candidate.empty(),"Invalid account");
    string account=R"({"id":"tester","username":"Tester","createdAt":1600000000000,"perfs":{"rapid":{"rating":1465},"puzzle":{"rating":1790}},"count":{"all":42,"win":21,"loss":20,"draw":1}})";
    l.request.job=Job::Exchange;l.request.stop=false;l.request.error.clear();l.request.body="{\"access_token\":\""+fake+"\"}";
    l.completed(now);check(l.request.job==Job::Account&&l.candidate==fake&&l.request.body.empty(),"OAuth reply verifies account before enabling play");
    reply("{}",401);
    l.login(fake);l.request.scopesSeen=true;reply(account);
    check(!l.connected(),"Missing board scope");
    {
        Session t;t.vault.root=root+"/";t.request.simulate=t.stream.simulate=true;
        t.login(fake,true);t.unknown=true;t.request.code=503;t.request.error="Unavailable";t.completed(now);
        check(!t.connected()&&t.restricted()&&t.candidate.empty(),"Failed login restore keeps uncertain state locked");
    }
    l.remember=persist;l.login(fake);reply(account);
    check(l.connected()&&l.me.rating[0]=="1465"&&l.me.rating[1]=="-"&&l.me.loss=="20"&&l.request.job==Job::Playing,"Fixture account and real ratings fields");
    reply(R"({"nowPlaying":[]})");
    if(persist){
        Session fresh;fresh.vault.root=l.vault.root;fresh.request.simulate=true;fresh.init(a.web.client);
        check(fresh.remember&&fresh.enabled&&fresh.request.job==Job::Account&&fresh.candidate==fake,"Restore on restart");
    }
    l.show(Lobby);snap("lobby");tap(lineBox(0,5));snap("setup");
    check(l.screen==Setup&&!l.rated,"Starts casual");
    check(requestBody(4,false,false).empty()&&requestBody(4,false,true).find("clock.limit=300")!=string::npos&&requestBody(6,true,true).find("clock.increment=20")!=string::npos&&requestBody(7,true,true).empty(),"No blitz seeks or bullet");
    check(requestBody(2,true,false)=="time=15&increment=10&variant=standard&rated=true","Rated seek form only, no network");
    Lines frames;int count=0;string raw="{\"n\":1}\r\n\n{\"n\":2}\n";
    for(char c:raw)ok=ok&&frames.feed(&c,1,[&](string&& msg){++count;return bool(parse(msg));});
    check(ok&&count==2&&frames.feed(raw.data(),raw.size(),[&](string&&){count++;return true;})&&count==4,"Fragments, multiple messages and heartbeats");
    string over(24577,'a');check(!frames.feed(over.data(),over.size(),[](string&&){return true;}),"Oversize stream rejected");
    tap(lineBox(0,5));snap("time-menu");tap(timeBox(0));
    tap(lineBox(4,5));tick();
    check(l.stream.job==Job::Events&&!l.request.busy(),"Open event stream before seek");
    l.stream.opened=true;tick();snap("search");check(l.searching&&l.request.path=="/api/board/seek","Seek dispatched");
    key(KEY_B);tick();check(!l.searching&&!l.stream.busy()&&l.request.job==Job::Playing,"Cancel seek and check pairing");reply(R"({"nowPlaying":[]})");
    tap(lineBox(0,5));l.direct=true;l.target="Partner";tap(lineBox(3,4));l.stream.opened=true;tick();
    check(l.request.path=="/api/challenge/Partner"&&l.request.form.find("clock.limit=600")!=string::npos,"Direct challenge form");
    reply(R"({"id":"Test1234","status":"created"})");
    incoming(R"({"type":"gameStart","game":{"gameId":"Test1234","opponent":{"username":"Partner"},"variant":{"key":"standard"},"speed":"rapid","source":"friend","compat":{"board":true}}})");
    tick();
    check(l.active()&&l.locked()&&l.stream.path=="/api/board/game/stream/Test1234"&&switchBlocked(l),"Match found, platform switch locked");
    auto state=[](string moves,string tail=""){return "{\"type\":\"gameState\",\"moves\":\""+moves+"\",\"wtime\":589000,\"btime\":590000,\"status\":\"started\""+tail+"}";};
    auto full=[&](string moves){return R"({"type":"gameFull","id":"Test1234","initialFen":"startpos","variant":{"key":"standard"},"speed":"rapid","white":{"id":"tester","name":"Tester","rating":1465},"black":{"id":"partner","name":"Partner","rating":1402},"createdAt":1600000000000,"clock":{"initial":600000,"increment":0},"state":)"+state(moves)+"}";};
    incoming(full(""));check(l.inPlay()&&l.match.side==1&&l.match.canMove(),"gameFull assigns color and turn");
    auto tile=[&](int sq){tap({40+sq%8*30,sq/8*30,30,30});};
    auto bit=[](int sq){return uint64_t(1)<<sq;};
    // Empty NDJSON heartbeats renew liveness even without a gameState.
    lichess::Pipe heartbeat;
    heartbeat.stream=true;heartbeat.job=Job::Game;heartbeat.opened=true;
    heartbeat.beat=100;
    check(heartbeat.expired(100+Pipe::heartbeatWindow+1)&&!heartbeat.expired(100+Pipe::heartbeatWindow)&&
          !heartbeat.expired(99),"Silent board stream timeout and early clock sample");
    heartbeat.opened=false;
    check(!heartbeat.expired(100+Pipe::heartbeatWindow+1),"Allow more time during TLS establishment");
    heartbeat.opened=true;
    heartbeat.code=200;
    char blank[]="\n";heartbeat.error.clear();
    check(Pipe::write(blank,1,1,&heartbeat)==1&&!Pipe::progress(&heartbeat,0,0,0,0)&&
          heartbeat.head.load()==heartbeat.tail.load(),"Blank keepalive refreshes timer without a JSON update");
    check(Session::reconnectDelay(0)==250&&Session::reconnectDelay(1)==500&&
          Session::reconnectDelay(9)==16000,"Fast first reconnect with bounded backoff");
    tile(52);
    check(l.selected==52&&l.targets(true)==(bit(44)|bit(36)),"White e2 shows e3 and e4, no other squares");
    a.hints=false;check(!l.targets(a.hints),"Legal moves setting off");a.hints=true;
    snap("targets");key(KEY_B);check(l.selected<0&&!l.targets(true),"B clears targets");
    l.focus=62;key(KEY_A);check(l.targets(true)==(bit(45)|bit(47)),"A selects knight and shows both legal jumps");
    tile(52);tile(36);
    check(!l.targets(true)&&l.match.shown().board[36]==chess::Pawn&&l.match.game.current().board[52]==chess::Pawn,"Immediate preview, authoritative game unchanged");
    snap("sending");
    check(!l.targets(true)&&!l.match.canMove(),"No move hints while waiting");
    check(l.request.path=="/api/board/game/Test1234/move/e2e4"&&!l.match.game.cursor&&l.match.pending=="e2e4","Touch sends UCI, no optimistic move");
    check(!l.submit({52,36},now),"Reject duplicate send");
    reply(R"({"ok":true})");check(!l.match.canMove()&&!l.match.game.cursor,"HTTP alone does not confirm board");
    now+=1400;tick();
    check(l.inPlay()&&l.match.pending=="e2e4","Keep healthy stream while waiting for gameState");
    incoming(state("e2e4"));incoming(state("e2e4 e7e5"));auto stamp=l.match.stamp;
    l.lastPost.measured=true;l.lastPost.total=117;l.confirmedMs=129;
    key(KEY_X);snap("diagnostics");key(KEY_B);
    key(KEY_START);snap("latency");key(KEY_B);
    incoming(R"({"type":"opponentGone","gone":true})");
    check(l.inPlay()&&l.match.canMove()&&l.reconnects==0,"Non-position event does not close the game stream");
    check(l.confirmedMs>0&&!l.match.previewing()&&l.match.shown().board[28]==-chess::Pawn,"Confirmed server event clears preview and measures delay");
    auto posHash=l.match.game.current().board;
    incoming(state("e2e4 e7e5 g1f3 a8a1"));
    check(l.match.game.moves.size()==2&&l.match.game.current().board==posHash,"Invalid suffix preserves board and notation");
    check(l.match.game.cursor==2&&l.match.game.positions.size()==3&&!l.inPlay(),"Rollback malformed multi-ply suffix");
    now+=500;tick();incoming(full("e2e4 e7e5"));stamp=l.match.stamp;
    check(l.inPlay()&&l.match.canMove(),"First reconnect completes after short backoff");
    tile(62);check((l.targets(true)&bit(45))!=0,"Knight selectable after recovery");key(KEY_B);
    incoming(state("e2e4 e7e5"));
    check(l.match.game.cursor==2&&l.match.stamp==stamp&&l.match.left(0,stamp+1000)==588000,"Duplicate state and server clock");
    snap("match");key(KEY_START);snap("actions");
    check(l.screen==Actions&&l.match.left(0,stamp+2000)==587000&&!a.bot.busy()&&!a.trainer.analyzer.busy(),"Clock keeps running in menu, no engine");
    key(KEY_B);incoming(state("e2e4 e7e5",",\"bdraw\":true"));
    key(KEY_START);tap(lineBox(2,5));check(l.request.path=="/api/board/game/Test1234/draw/no","Reject draw");reply(R"({"ok":true})");
    incoming(state("e2e4 e7e5 g1g8"));check(!l.match.ready&&l.match.game.cursor==2,"Corrupt state triggers reconnect");
    now+=3000;tick();incoming(full("e2e4 e7e5 g1f3 b8c6"));
    check(l.match.game.cursor==4&&l.match.canMove(),"Reconnected full position");
    l.selected=61;
    check((l.targets(true)&bit(25))!=0,"Bishop diagonal from f1 opens after e4");
    l.selected=-1;
    key(KEY_START);tap(lineBox(2,4));check(l.screen==Confirm&&!l.request.busy(),"Resignation requires confirmation");key(KEY_B);
    checkEndSound([&]{
        incoming(R"({"type":"gameState","moves":"e2e4 e7e5 g1f3 b8c6","status":"resign","winner":"white","wtime":588800,"btime":560000})");
    },"Online win triggers audio immediately during board hold");
    check(l.screen==Finish&&!l.locked()&&l.saved&&l.match.result==1,"Server result and automatic save");
    check(l.finalBoardUntil>=now+1500&&l.match.left(0,now+3000)==588800,"Online result stops clocks before reveal");
    snap("online-final");
    key(KEY_B);tap(ui::cancel);
    now=l.finalBoardUntil-1;l.pump(a,now);
    check(l.screen==Finish&&l.finalBoardUntil==now+1,"Online result ignores early input through 1499 ms");
    l.pump(a,++now);
    check(!l.finalBoardUntil&&l.screen==Finish,"Online result at 1500 ms");snap("result");
    premium::LibraryGame stored;
    check(a.library.load(localId("Test1234"),stored)&&stored.meta.source==premium::Source::Lichess&&stored.meta.site=="https://lichess.org/game/Test1234"&&stored.moves.size()==4&&premium::libraryStats({},a.library).games==0,"Stable library ID, no bot stat");
    check(online::saveGame(a.library,stored)=="Already in My Games","No duplicate import");
    string error;auto fp=fopen((root+"/export.pgn").c_str(),"wb");
    ok=fp&&premium::writePgn(fp,premium::asPgn(stored),error);if(fp)fclose(fp);
    premium::PgnGame pgn;check(ok&&premium::parsePgn(readSmall(root+"/export.pgn"),pgn,error)&&fromSite(pgn.site)==stored.meta.id,"PGN with original case-sensitive ID");
    key(KEY_B);tick();l.refresh();
    reply(R"({"nowPlaying":[{"gameId":"Test1234","variant":{"key":"standard"},"speed":"rapid","opponent":{"username":"Partner"}},{"gameId":"NoBullet","variant":{"key":"standard"},"speed":"bullet"}]})");
    check(l.games.size()==1&&l.locked(),"Filter ongoing games, resume offered");
    snap("resume");tap(lineBox(0,5));tick();incoming(full("e2e4 e7e5"));check(l.match.game.cursor==2&&l.inPlay(),"Resume by ID");
    incoming(R"({"type":"gameState","moves":"e2e4 e7e5","status":"draw","wtime":0,"btime":0})");
    check(l.restricted(),"Other unsupported ongoing game keeps fair play locked");
    check(l.finalBoardUntil>now,"Draw preserves final position");now=l.finalBoardUntil;tick();
    key(KEY_B);tick();l.refresh();reply(R"({"nowPlaying":[]})");
    check(!l.restricted(),"Only verified empty account clears remaining game lock");
    l.logout();tick();check(!l.connected()&&l.vault.load().empty(),"Sign out clears local state");
    chess::Game g;for(auto u:{"e2e4","e7e5","g1f3","b8c6","f1c4","g8f6","e1h1"})ok=playUci(g,u);
    check(ok&&g.current().board[62]==chess::King,"King to rook notation");
    l.login(fake);reply(R"({"id":"second","username":"Second"})");reply(R"({"nowPlaying":[]})");
    check(l.me.name=="Second","Change account without persisting");
    l.logout();tick();
    l.login(fake);reply(account);reply(R"({"nowPlaying":[]})");
    tap(lineBox(1,5));l.stream.opened=true;snap("inbox");
    incoming(R"({"type":"challenge","challenge":{"id":"Test1234","challenger":{"id":"partner","name":"Partner"},"variant":{"key":"standard"},"rated":false,"status":"created","speed":"rapid","timeControl":{"type":"clock","limit":600,"increment":0,"show":"10+0"}},"compat":{"board":true}})");
    snap("invite");check(l.screen==Invite&&l.offer.name=="Partner","Incoming human invitation");
    tap(lineBox(1,2));check(l.request.path=="/api/challenge/Test1234/accept","Explicit acceptance");
    reply(R"({"ok":true})");tick();
    auto blackFull=full("e2e4");blackFull.replace(blackFull.find("\"tester\""),8,"\"other\"");
    blackFull.replace(blackFull.find("\"partner\""),9,"\"tester\"");
    auto downKnight=blackFull;
    downKnight.replace(downKnight.find("e2e4"),4,"e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5c6");
    incoming(downKnight);
    check(l.match.side==-1&&l.match.material*l.match.side==-3&&l.match.captured[0][chess::Knight]==1,"Black down a knight on rotated board");
    snap("black-material");
    incoming(blackFull);
    check(l.match.material==0&&!l.match.captured[0][chess::Knight],"Full snapshot resets both material columns");
    check(l.inPlay()&&l.match.side==-1,"Black from account ID");tile(63-12);
    check(l.targets(true)==(bit(20)|bit(28)),"Rotated black board shows e6 and e5");
    snap("black-targets");tile(63-28);
    check(l.request.path=="/api/board/game/Test1234/move/e7e5","Black touch mapping");
    reply("{}",400);check(!l.inPlay()&&l.match.game.cursor==1,"Rejected POST does not move");
    now+=14000;tick();incoming(blackFull);
    check(l.inPlay()&&l.match.canMove()&&l.match.pending.empty(),"Failed command resolved by authoritative snapshot");
    key(KEY_START);tap(lineBox(1,2));tap(lineBox(1,2));
    check(l.request.path=="/api/board/game/Test1234/abort","Explicit abort request before both first moves");reply("{}",400);
    incoming(state("e2e4 e7e5"));key(KEY_START);tap(lineBox(1,4));tap(lineBox(1,2));
    check(l.request.path=="/api/board/game/Test1234/draw/yes","Offer draw after confirmation");reply(R"({"ok":true})");
    incoming(state("e2e4 e7e5",",\"wdraw\":true"));key(KEY_START);tap(lineBox(1,5));tap(lineBox(1,2));
    check(l.request.path=="/api/board/game/Test1234/draw/yes","Accept offered draw after confirmation");reply(R"({"ok":true})");
    check(!l.match.ended,"Rejected abort and draw acknowledgement never decide the game");
    key(KEY_START);tap(lineBox(3,5));tap(lineBox(1,2));
    check(l.request.path=="/api/board/game/Test1234/resign","Explicit resignation");reply(R"({"ok":true})");
    incoming(R"({"type":"gameState","moves":"e2e4 e7e5","status":"aborted","wtime":0,"btime":0})");
    check(l.screen==Finish&&!l.finalBoardUntil&&!l.saved&&!l.match.result,"Aborted game not a win or loss");key(KEY_B);tick();
    l.enter("Test1234");tick();
    incoming(full("a2a4 h7h5 a4a5 h5h4 a5a6 h4h3 a6b7 h3g2"));
    tile(9);tile(0);check(l.screen==Promotion&&!l.request.busy(),"Promotion requires human selection");
    snap("piece-promotion");
    tap(ui::promotion(3));check(l.request.path=="/api/board/game/Test1234/move/b7a8n","Knight promotion UCI");
    l.stream.code=200;tick();check(!l.inPlay()&&l.locked()&&switchBlocked(l),"Stream loss keeps fair play locked");
    reply("{}",400);now+=40000;tick();incoming(full("a2a4 h7h5 a4a5 h5h4 a5a6 h4h3 a6b7 h3g2 b7a8n"));
    check(l.match.game.current().board[0]==chess::Knight&&l.match.pending.empty(),"Server confirms knight on reconnect");
    check(l.match.material==7,"Promotion and captured rook count together");
    incoming(R"({"type":"gameState","moves":"a2a4 h7h5 a4a5 h5h4 a5a6 h4h3 a6b7 h3g2 b7a8n","status":"aborted","wtime":0,"btime":0})");
    key(KEY_B);tick();l.logout();tick();



    check(a.library.load(localId("Test1234"),stored),"Saved game survives replay");

    // Replies may race, fail or vanish. Only a human tap sends a POST.
    l.login(fake);reply(account);reply(R"({"nowPlaying":[]})");
    l.enter("Test1234");tick();incoming(full(""));
    tile(52);tile(36);
    incoming(state("e2e4"));incoming(state("e2e4 e7e5"));
    check(l.request.busy()&&l.maySelect(),"New selection possible before old HTTP reply");
    tile(62);tile(45);
    check(l.deferred&&l.match.pending=="g1f3"&&!l.submit({62,45},now),"One manual reply while old request closes");
    tick();
    check(!l.deferred&&l.request.busy()&&l.request.path=="/api/board/game/Test1234/move/g1f3","Dispatch buffered move once");
    reply(R"({"ok":true})");
    now+=2300;tick();check(!l.inPlay()&&!l.match.pending.empty(),"Missing stream echo after ACK triggers resync");
    now+=500;tick();incoming(full("e2e4 e7e5 g1f3 b8c6"));
    check(l.match.game.cursor==4&&l.match.canMove()&&!l.request.busy(),"Reconnect without replaying POST");
    tile(33);check(l.selected==-1,"Empty square cannot start a move");
    tile(51);tile(35);
    now+=10000;tick();check(l.inPlay()&&l.match.pending=="d2d4","No stream reset during slow POST");
    incoming(state("e2e4 e7e5 g1f3 b8c6 d2d4"));
    reply("{}",502);check(l.inPlay()&&l.match.pending.empty(),"Stream proof wins over late HTTP failure");
    incoming(state("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4"));
    check(l.match.material*l.match.side==-1&&l.match.captured[1][chess::Pawn]==1,"Player down a pawn");
    tile(45);check((l.targets(true)&bit(35))!=0,"Capture highlighted on occupied square");snap("capture-targets");
    tile(35);l.request.error="Timeout";reply("",503);
    check(l.inPlay()&&!l.match.pending.empty(),"Uncertain send keeps receiving updates");
    incoming(state("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4"));
    check(!l.match.previewing()&&l.inPlay()&&l.match.game.cursor==7,"Late stream confirms ambiguous POST exactly once");
    incoming(state("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4 g8f6"));
    tile(51);tile(62);
    tile(50);tile(34);reply(R"({"ok":true})");
    now+=2300;tick();now+=3000;tick();incoming(full("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4 g8f6"));
    check(l.match.canMove()&&l.match.pending.empty()&&!l.request.busy()&&l.match.shown().board[50]==chess::Pawn,"Snapshot discards unconfirmed preview, no automatic resend");

    tile(52);check(!l.targets(true),"No stale marker on vacated source");
    tile(50);tile(34);
    check(l.request.busy()&&l.request.path=="/api/board/game/Test1234/move/c2c4","Only a new tap can resubmit");
    l.stream.code=200;tick();
    check(!l.inPlay()&&l.request.busy()&&l.match.pending=="c2c4","Stream ends while move POST is still in flight");
    now+=20000;tick();check(l.stream.busy()&&l.request.busy(),"Resume game independently of outstanding command");
    auto prior="e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4 g8f6";
    incoming(full(prior));
    check(!l.match.canMove()&&l.match.pending=="c2c4","Early snapshot cannot unlock duplicate submission");
    reply(R"({"ok":true})");incoming(state(string(prior)+" c2c4"));
    check(l.match.pending.empty()&&l.match.game.cursor==9&&l.inPlay(),"Stream catches up after POST and reconnect race");
    check(l.mayPlan(),"May plan move during opponent turn");
    tile(57);tile(42);
    check(l.premove.from==57&&!l.request.busy(),"Manual premove waits without request");
    key(KEY_B);check(l.premove.from<0,"Cancel premove");
    tile(57);tile(42);snap("premove");
    incoming(state(string(prior)+" c2c4 d7d6"));
    check(l.match.pending=="b1c3"&&l.request.busy(),"Confirmed opponent move releases premove");
    reply(R"({"ok":true})");incoming(state(string(prior)+" c2c4 d7d6 b1c3"));
    tile(35);tile(25);check(l.premove.from==35,"Second premove recorded");
    incoming(state(string(prior)+" c2c4 d7d6 b1c3 c6d4"));
    check(l.premove.from<0&&!l.request.busy(),"Captured knight cancels premove without POST");
    l.stream.cancel();l.request.cancel();tick();l.match=Match{};l.show(Lobby);l.logout();tick();
    {
        Session t;t.request.simulate=t.stream.simulate=true;
        t.stream.start(Job::Game,"/unused");t.match.ready=true;t.match.side=1;t.show(Board);
        auto& p=t.match.game.positions.front();
        p.board.fill(0);p.board[60]=chess::King;p.board[4]=-chess::King;
        p.board[56]=chess::Rook;p.board[63]=chess::Rook;t.selected=60;
        check((t.targets(true)&(bit(58)|bit(62)))==(bit(58)|bit(62)),"Both legal castling targets");
        p.board[52]=chess::Rook;p.board[12]=-chess::Rook;p.board[4]=0;p.board[0]=-chess::King;
        t.selected=52;check(!(t.targets(true)&bit(51))&&(t.targets(true)&bit(12)),"Pin restricts legal targets");
        p.board[52]=0;p.board[12]=0;p.board[27]=-chess::Pawn;p.board[28]=chess::Pawn;p.ep=19;t.selected=28;
        check((t.targets(true)&bit(19))!=0,"En passant destination");
        p.board[28]=0;p.board[8]=chess::Pawn;p.board[0]=0;p.board[4]=-chess::King;p.ep=-1;t.selected=8;
        check(t.targets(true)==bit(0),"One target for four promotion choices");
        t.match.ready=false;check(!t.targets(true),"No targets while synchronizing");
    }
#include "experience_checks.hpp"
#include "update_checks.hpp"
#include "tournaments_checks.hpp"
#ifdef BOARD_PUBLIC
    l.request.simulate=false;l.stream.simulate=false;
    auto wait=[&](){auto end=nowMs()+30000;while(l.busy()&&nowMs()<end){aptMainLoop();l.pump(a,nowMs());svcSleepThread(15000000);}};
    auto timing=[&](const char* path){
        const auto& t=l.request.timing;
        fprintf(log,"TLS %s connects=%ld handshake=%llu ms total=%llu ms\n",path,
            t.connections,(unsigned long long)t.handshake,(unsigned long long)t.total);
        fflush(log);
    };
    l.schedule(true);wait();timing("schedule");
    fprintf(log,"PUBLIC schedule HTTP %ld %s\n",l.request.code,l.notice.c_str());
    check(l.request.code==200&&!l.eventsData.schedule[0].empty(),"LIVE standard Arena schedule");
    if(!l.eventsData.schedule[0].empty()&&l.request.code==200){
        snap("live-schedule");tap(publicItem(0));wait();
        fprintf(log,"PUBLIC standings HTTP %ld %s\n",l.request.code,l.notice.c_str());
        check(l.request.code==200&&l.screen==Standings,"LIVE public Arena details");snap("live-standings");
        if(l.screen==Standings&&!online::lichessPaused()){
            tap(lineBox(0,lichess::rows(l)));wait();
            fprintf(log,"PUBLIC arena games HTTP %ld records %u replays %u\n",l.request.code,l.request.records,unsigned(l.eventsData.exports.size()));
            check(l.request.code==200&&l.screen==EventGames&&l.request.records<=12,"LIVE tournament export capped at 12 complete records");
            if(!l.eventsData.exports.empty()){
                premium::LibraryGame g;check(l.eventsData.exports[0].convert(g),"LIVE tournament PGN conversion");
                snap("live-event-games");
            }
        }
    }
    if(!l.eventsData.schedule[2].empty()&&!online::lichessPaused()){
        l.show(Schedule);l.eventsData.group=2;l.eventsData.offset=0;tap(publicItem(0));wait();
        if(l.screen==Standings){
            tap(lineBox(0,lichess::rows(l)));wait();
            fprintf(log,"PUBLIC finished event HTTP %ld scanned %u replays %u\n",l.request.code,l.request.scanned,unsigned(l.eventsData.exports.size()));
            premium::LibraryGame g;
            check(l.request.code==200&&l.screen==EventGames&&!l.eventsData.exports.empty()&&l.eventsData.exports.front().convert(g),"LIVE completed Arena replay with verified PGN");
            snap("finished-games");
        }else check(false,"LIVE completed Arena details");
    }
    l.loadLeaders();wait();
    fprintf(log,"PUBLIC leaders HTTP %ld %s\n",l.request.code,l.notice.c_str());
    check(l.request.code==200&&l.screen==Leaders&&!l.eventsData.leaders.empty(),"LIVE leaderboard ratings");
    l.show(Lobby);
    l.query("DrNykterstein");wait();timing("profile");
    fprintf(log,"PUBLIC profile HTTP %ld %s\n",l.request.code,l.notice.c_str());
    check(l.screen==lichess::Profile&&l.view.id=="drnykterstein","LIVE public profile over verified TLS");
    if(l.screen==lichess::Profile){
        snap("profile");
        auto restUntil=nowMs()+18000;
        while(aptMainLoop()&&nowMs()<restUntil)svcSleepThread(30000000);
        auto publicPost=[&](){
            bool started=l.request.start(Job::Profile,"/api/users",{},"thibault");
            auto end=nowMs()+25000;
            while(started&&nowMs()<end){
                if(l.request.join())break;
                aptMainLoop();svcSleepThread(10000000);
            }
            timing("public-read-POST");
            return started&&!l.request.busy()&&l.request.code==200&&l.request.timing.measured&&
                   l.request.timing.connections==0&&l.request.body.find("thibault")!=string::npos;
        };
        bool warm=publicPost();
        check(warm,"LIVE read-only POST reuses TLS after 18 s idle");
        if(warm)check(publicPost(),"LIVE second read-only POST on same connection");
        l.ratings();wait();timing("ratings");
        fprintf(log,"PUBLIC ratings HTTP %ld %s\n",l.request.code,l.notice.c_str());
        bool hasRatings=l.screen==Ratings&&!l.chart.line.empty();
        check(l.request.code==200&&(hasRatings||l.notice=="No cached history"),"LIVE public rating history response or documented empty cache");
        if(hasRatings){snap("public-trend");key(KEY_B);}
        l.list(l.view.name);wait();timing("history");
        check(l.request.timing.measured&&l.request.timing.connections==0&&l.request.code==200,"LIVE same HTTPS connection reused between requests");
        fprintf(log,"PUBLIC games HTTP %ld %s\n",l.request.code,l.notice.c_str());
        check(!l.history.empty(),"LIVE completed games NDJSON");
        if(!l.history.empty()){
            snap("archive");int converted=0;
            for(auto& h:l.history){premium::LibraryGame archive;if(h.convert(archive))converted++;}
            fprintf(log,"PUBLIC PGNs %d/%d\n",converted,int(l.history.size()));
            check(converted==int(l.history.size()),"LIVE PGN conversion");
        }
        // Exercise the real transport streaming callback on a finite public NDJSON export.
        Pipe probe;probe.client=&a.web.client;
        bool started=probe.start(Job::Events,"/api/games/user/DrNykterstein?max=2&ongoing=false&finished=true&evals=false&clocks=false");
        auto end=nowMs()+25000;int rows=0;string row;
        while(started&&nowMs()<end){
            while(probe.pop(row))if(parse(row))++rows;
            if(probe.join())break;
            aptMainLoop();svcSleepThread(15000000);
        }
        check(started&&!probe.busy()&&probe.code==200&&rows==2,"LIVE public NDJSON over streaming transport, no auth");
    }
    if(!online::lichessPaused()){
        a.openService(services::Explore);
        a.svc.source=1;a.svc.due=0;a.queryPosition();wait();
        fprintf(log,"PUBLIC cloud HTTP %ld %s\n",l.request.code,a.svc.message.c_str());
        check(l.request.code==200&&!a.svc.items.empty(),"LIVE cloud evaluations from starting position");
        snap("cloud");
        a.trainer.analyzer.cancel();
        a.openService(services::Endings);
        a.svc.source=2;a.svc.due=0;a.queryPosition();wait();
        fprintf(log,"PUBLIC table HTTP %ld %s\n",l.request.code,a.svc.message.c_str());
        check(l.request.code==200&&!a.svc.items.empty(),"LIVE tablebase on queen ending");
        snap("tablebase");
        a.openService(services::Television);a.serviceTick();
        auto end=nowMs()+16000;
        while(l.stream.busy()&&nowMs()<end&&a.svc.players[0].empty()){
            aptMainLoop();l.pump(a,nowMs());svcSleepThread(30000000);
        }
        check(!a.svc.players[0].empty()&&a.svc.tvLive,"LIVE featured TV position");
        snap("television");
        l.stream.cancel();wait();
        fprintf(log,"PUBLIC tv HTTP %ld %s\n",l.stream.code,l.stream.error.c_str());
    }
#endif
    {
        Session t;t.vault.root=root+"/";t.request.simulate=t.stream.simulate=true;
        t.token=fake;t.me.id="localtest";t.favorites.load(t.vault.root,"favorites",t.me.id);
        auto file=t.favorites.path;
        check(t.favorites.put("Guest")&&!readSmall(file).empty()&&t.eraseLocalLists()&&readSmall(file).empty()&&!t.connected(),"Remove local player lists and sign out");
    }
    l.request.cancel();l.stream.cancel();l.match=Match{};l.games.clear();l.unknown=l.detached=l.searching=l.waitingAccept=l.cancelling=false;
    a.playing=false;a.colorChoice=1;a.startGame();check(a.flipped&&a.humanSide<0,"Auto orient as Black");
    a.colorChoice=0;a.startGame();
    check(a.playing&&!a.flipped&&a.game.current().side==1,"White orientation");
    a.choose(52);snap("computer");
    const bool savedPalette=art::cool;
    art::applyPalette(false);snap("computer-green");art::applyPalette(savedPalette);
    a.choose(36);
    check(a.game.cursor==1&&a.game.moves.front()=="e4","Local tap commits move");
    a.undo();check(a.game.cursor==0,"Local undo before reply");
    for(int j=0;j<2;j++)for(chess::Move m:{chess::Move{62,45},{6,21},{45,62},{21,6}})a.game.play(m);
    a.go(15);snap("claim");
    check(a.drawClaim=="Claim draw","Pause shows optional claim");
    tap(ui::entry(15,6));check(a.result=="Draw","Touch claims local draw");
    online::pauseLichess();check(!l.request.start(Job::Profile,"/api/user/public")&&online::lichessPaused(),"429 global backoff");
    fprintf(log,"Done\n");fclose(log);
    a.audio.close();
    if(ui::reviewSheet)C2D_SpriteSheetFree(ui::reviewSheet);
    C2D_SpriteSheetFree(ui::sheet);C2D_SpriteSheetFree(art::pieceSheet);
    C2D_TextBufDelete(tb);C2D_Fini();C3D_Fini();a.practice.bank.close();romfsExit();gfxExit();return 0;
}

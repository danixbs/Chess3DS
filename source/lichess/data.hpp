#pragma once
#include "pairing.hpp"
#include "../tactics_format.hpp"
namespace lichess {
using online::get;
using online::str;
using online::num;
using online::parse;
using std::to_string;
inline bool gameId(const string& s){return s.size()==8&&online::validName(s);}
inline string localId(const string& s){return gameId(s)?"li-"+premium::hexText(s):"";}
inline string fromSite(const string& site){
    const string base="https://lichess.org/";
    if(site.rfind(base,0)!=0)return {};
    string key=site.substr(base.size());if(key.rfind("game/",0)==0)key.erase(0,5);
    return localId(key);
}
inline string dateOf(json_t* o,const char* key){
    auto v=get(o,key);if(!json_is_integer(v))return {};
    time_t ts=json_integer_value(v)/1000;std::tm t{};char out[16];
    if(!gmtime_r(&ts,&t)||!strftime(out,sizeof(out),"%Y.%m.%d",&t))return {};
    return out;
}
struct User {
    string name,id,joined,info,title,rating[6],games,win,loss,draw;
    bool bot=false,kid=false;
    bool decode(json_t* p){
        name=str(p,"username");id=str(p,"id");
        if(!online::validName(name)||premium::lowerText(name)!=id||json_is_true(get(p,"disabled")))return false;
        title=str(p,"title").substr(0,5);bot=title=="BOT";kid=json_is_true(get(p,"kid"));
        joined=dateOf(p,"createdAt");info=str(get(p,"profile"),"flag");
        auto count=get(p,"count");games=num(count,"all");win=num(count,"win");loss=num(count,"loss");draw=num(count,"draw");
        const char* keys[]={"rapid","blitz","bullet","classical","correspondence","puzzle"};
        for(int i=0;i<6;i++){
            auto perf=get(get(p,"perfs"),keys[i]);rating[i]=num(perf,"rating");
            if(rating[i]!="-"&&json_is_true(get(perf,"prov")))rating[i]+="?";
        }
        return true;
    }
};
struct Assessment {
    int score=0;
    bool valid=false;
    string verdict,variation;
    void read(json_t* node){
        auto cp=get(node,"eval"),mate=get(node,"mate");
        if(json_is_integer(cp)&&std::abs(double(json_integer_value(cp)))<29000){
            score=int(json_integer_value(cp));valid=true;
        }else if(json_is_integer(mate)&&std::abs(double(json_integer_value(mate)))<=100&&json_integer_value(mate)!=0){
            int n=int(json_integer_value(mate));score=(n>0?1:-1)*(30000-2*abs(n));valid=true;
        }
        verdict=str(get(node,"judgment"),"name").substr(0,14);
        variation=str(node,"variation").substr(0,68);
    }
};
struct Archive {
    string id,pgn,label,date,speed,winner,whiteId,blackId;
    std::vector<Assessment> analysis;
    bool decode(json_t* obj,bool tournament=false){
        id=str(obj,"id");pgn=str(obj,"pgn");
        auto players=get(obj,"players");
        auto who=[&](const char* side){return str(get(get(players,side),"user"),"name");};
        string w=who("white"),b=who("black");
        date=dateOf(obj,"createdAt");
        label=w+" - "+b;
        whiteId=premium::lowerText(w);blackId=premium::lowerText(b);
        speed=str(obj,"speed");winner=str(obj,"winner");
        auto data=get(obj,"analysis");
        size_t count=json_array_size(data);
        if(count>0&&count<=1024){
            analysis.resize(count);
            for(size_t i=0;i<count;i++)analysis[i].read(json_array_get(data,i));
        }
        return gameId(id)&&(tournament?replayCandidate(obj):str(obj,"variant")=="standard")&&!pgn.empty()&&
            !w.empty()&&!b.empty()&&str(obj,"status")!="started"&&str(obj,"status")!="created";
    }
    bool convert(premium::LibraryGame& out)const{
        premium::PgnGame p;string error;
        if(!premium::parsePgn(pgn,p,error)||p.outcome<1||p.moves.empty()||fromSite(p.site)!=localId(id))return false;
        out=premium::importedGame(p,localId(id),pgn);out.meta.source=premium::Source::Lichess;return true;
    }
};
inline bool compatible(json_t* event,bool direct=false){
    string speed=str(event,"speed");
    return str(get(event,"variant"),"key")=="standard"&&!json_is_false(get(get(event,"compat"),"board"))&&
        (speed=="rapid"||speed=="classical"||(speed=="blitz"&&(direct||str(event,"source")=="friend"||str(event,"source")=="api"||json_is_true(get(get(event,"compat"),"board")))));
}
struct Ongoing {
    string id,opponent,speed;
    bool decode(json_t* event){
        auto opp=get(event,"opponent");
        id=str(event,"gameId");if(id.empty())id=str(event,"id");
        speed=str(event,"speed");opponent=str(opp,"username");
        bool ai=json_is_integer(get(opp,"ai"))||str(event,"source")=="ai";
        if(ai)opponent="Lichess AI "+num(opp,"ai");
        return gameId(id)&&compatible(event,ai)&&str(opp,"title")!="BOT";
    }
};
struct Invitation {
    string id,name,description,rating;
    Ms until=0;
    bool decode(json_t* e,const string& me){
        auto c=get(e,"challenge"),u=get(c,"challenger"),t=get(c,"timeControl");
        if(str(c,"direction")=="out"||(!str(get(c,"destUser"),"id").empty()&&str(get(c,"destUser"),"id")!=me)||!compatible(c,true)||json_is_false(get(get(e,"compat"),"board"))||str(c,"status")!="created"||
           str(t,"type")!="clock"||str(u,"id")==me||str(u,"title")=="BOT"||!json_is_boolean(get(c,"rated")))return false;
        auto candidate=str(c,"id"),user=str(u,"name");if(!gameId(candidate)||!online::validName(user))return false;
        id=candidate;name=user;rating=num(u,"rating");if(rating!="-"&&json_is_true(get(u,"provisional")))rating+="?";
        description=str(t,"show");if(description.empty())description=num(t,"limit")+"s + "+num(t,"increment");
        description+=json_is_true(get(c,"rated"))?" / Rated":" / Casual";
        return true;
    }
};
inline string uciMove(const chess::Position& p,chess::Move m){
    if(!tactics::legal(p,m))return {};
    string s=chess::square(m.from)+chess::square(m.to);
    if(abs(p.board[m.from])==chess::Pawn&&(m.to<8||m.to>=56))s+="nbrq"[m.promotion-chess::Knight];
    return s;
}
inline bool playUci(chess::Game& g,string token){
    // Lichess also emits king-to-rook castling on standard boards.
    if(token.size()==4&&token[0]=='e'&&token[1]==token[3]&&(token[1]=='1'||token[1]=='8')&&
       abs(g.current().board[chess::parseSquare('e',token[1])])==chess::King){
        if(token[2]=='h')token[2]='g';
        if(token[2]=='a')token[2]='c';
    }
    chess::Move m;return tactics::uci(g.current(),token,m)&&g.play(m);
}
struct Match {
    string id,players[2],ratings[2],date,tc,moves,status,pending;
    int side=0,result=0;
    int seconds=0,increment=0,material=0,ai=0;
    string titles[2],delta[2],duration;
    int captured[2][6]{};
    bool tournament=false,ownUndo=false,otherUndo=false,gone=false;
    Ms claimAt=0;
    void presence(json_t* e,Ms now){
        gone=json_is_true(get(e,"gone"));claimAt=0;
        auto t=get(e,"claimWinInSeconds");
        if(gone&&json_is_integer(t)&&json_integer_value(t)>=0&&json_integer_value(t)<=3600)
            claimAt=now+1000*json_integer_value(t);
    }
    void countMaterial(){
        static const int value[]={0,1,3,3,5,9,0};
        material=0;
        for(int p:game.current().board)material+=(p>0?1:-1)*value[abs(p)];
        memset(captured,0,sizeof(captured));
        for(size_t i=1;i<=game.cursor;i++){
            const auto& p=game.positions[i-1];auto m=game.positions[i].last;
            int k=abs(p.board[m.to]);
            if(!k&&abs(p.board[m.from])==chess::Pawn&&p.ep==m.to)k=chess::Pawn;
            if(k&&k<6)++captured[p.side==1?0:1][k];
        }
    }
    void changes(json_t* p,int index){
        auto d=get(p,"ratingDiff");
        if(json_is_integer(d)&&std::abs(double(json_integer_value(d)))<=10000)
            delta[index]=(json_integer_value(d)>=0?"+":string{})+to_string(json_integer_value(d));
    }
    void summary(json_t* p){
        if(!ended||str(p,"id")!=id||str(p,"status")!=status)return;
        auto a=get(p,"createdAt"),b=get(p,"lastMoveAt");
        if(json_is_integer(a)&&json_is_integer(b)&&json_integer_value(a)>0&&json_integer_value(b)>=json_integer_value(a)){
            auto t=(json_integer_value(b)-json_integer_value(a))/1000;
            duration=to_string(t/60)+":"+(t%60<10?"0":"")+to_string(t%60);
        }
        auto pp=get(p,"players");
        for(int i=0;i<2;i++){
            auto who=get(pp,i?"black":"white");
            if(rated&&!players[i].empty()&&premium::lowerText(players[i])==str(get(who,"user"),"id"))changes(who,i);
        }
    }
    string displayTime()const{
        return to_string(seconds/60)+(seconds%60?":"+string(seconds%60<10?"0":"")+to_string(seconds%60):string{})+"+"+to_string(increment);
    }
    string reason()const{
        if(status=="mate")return "Checkmate";
        if(status=="resign")return "Resignation";
        if(status=="stalemate")return "Stalemate";
        if(status=="timeout")return "Player left";
        if(status=="outoftime")return "Time expired";
        if(status=="aborted")return "Game aborted";
        if(status=="noStart")return "Game not started";
        if(status=="draw")return "Draw";
        if(status=="insufficientMaterialClaim")return "Insufficient material";
        if(status=="cheat")return "Fair play decision";
        return "Game over";
    }
    bool ended=false,ready=false,ownDraw=false,otherDraw=false,rated=false;
    chess::Game game;
    // A visual copy only. Turn, legal input, server clocks and archive always
    // use game, including during promotion, reconnects and rejected moves.
    chess::Position preview;
    bool previewing()const{return ready&&!ended&&!pending.empty();}
    const chess::Position& shown()const{return previewing()?preview:game.current();}
    Ms clocks[2]{},stamp=0,sentAt=0;
    Ms left(int i,Ms now)const{
        bool running=!ended&&game.cursor>=2&&game.current().side==(i?-1:1);
        return clocks[i]-(running&&now>stamp?std::min(clocks[i],now-stamp):0);
    }
    bool canMove()const{return ready&&!ended&&pending.empty()&&game.current().side==side;}
    string queue(chess::Move m,Ms now){
        if(!canMove())return {};
        pending=uciMove(game.current(),m);
        if(!pending.empty()){preview=game.current();preview.apply(m);sentAt=now;}
        return pending;
    }
    bool update(json_t* root,const string& me,Ms now){
        if(ended)return true;
        bool full=str(root,"type")=="gameFull";
        if(!full&&str(root,"type")!="gameState")return false;
        auto s=full?get(root,"state"):root;
        if(str(s,"type")!="gameState")return false;
        if(!full&&!ready)return false;
        if(full){
            if(str(root,"id")!=id||!compatible(root,true)||(get(root,"initialFen")&&str(root,"initialFen")!="startpos"))return false;
            auto w=get(root,"white"),b=get(root,"black");
            auto c=get(root,"clock");auto initial=get(c,"initial"),inc=get(c,"increment");
            if(me.empty()||(str(w,"id")==me)==(str(b,"id")==me)||!json_is_integer(initial)||!json_is_integer(inc))return false;
            if(json_integer_value(initial)<0||json_integer_value(initial)>10800000||json_integer_value(inc)<0||json_integer_value(inc)>180000)return false;
            seconds=json_integer_value(initial)/1000;increment=json_integer_value(inc)/1000;
            tournament=!str(root,"tournamentId").empty();ai=0;
            claimAt=0;gone=false;
            side=str(w,"id")==me?1:-1;players[0]=str(w,"name");players[1]=str(b,"name");
            ratings[0]=num(w,"rating");ratings[1]=num(b,"rating");
            for(int i=0;i<2;++i){
                auto player=i?b:w;
                titles[i]=str(player,"title").substr(0,5);
                if(get(player,"aiLevel"))ai=int(json_integer_value(get(player,"aiLevel")));
                if(get(player,"aiLevel"))players[i]="Stockfish "+num(player,"aiLevel");
                if(ratings[i]!="-"&&json_is_true(get(player,"provisional")))ratings[i]+="?";
                changes(player,i);
            }
            rated=json_is_true(get(root,"rated"));
            date=dateOf(root,"createdAt");tc=to_string(seconds)+"+"+to_string(increment);
        }
        const string st=str(s,"status"),winner=str(s,"winner"),line=str(s,"moves");
        const string known=" created started aborted mate resign stalemate timeout draw outoftime cheat noStart unknownFinish insufficientMaterialClaim variantEnd ";
        if(st.empty()||st.find(' ')!=string::npos||known.find(" "+st+" ")==string::npos||
           !json_is_string(get(s,"moves"))||line.size()>12288||(!winner.empty()&&winner!="white"&&winner!="black"))return false;
        Ms ms[2];
        for(int i=0;i<2;++i){
            auto t=get(s,i?"btime":"wtime");
            if(!json_is_integer(t)||json_integer_value(t)<0||json_integer_value(t)>604800000)return false;
            ms[i]=json_integer_value(t);
        }
        // Shorter, exact prefixes are server takebacks. A changed branch
        // requires a complete gameFull before input can be enabled again.
        bool rollback=!full&&line.size()<moves.size()&&(line.empty()||moves.rfind(line+" ",0)==0);
        if(!full&&!rollback&&line!=moves&&!moves.empty()&&line.rfind(moves+" ",0)!=0)return false;
        if(!line.empty()&&(line.back()==' '||line.front()==' '||line.find("  ")!=string::npos))return false;
        bool same=line==moves;
        if(rollback)full=true;
        if(!same||full){
            // Append verified plies in place. Roll back the entire suffix
            // on malformed data. Only a new snapshot rebuilds the history.
            chess::Game rebuilt;
            auto& candidate=full?rebuilt:game;
            size_t before=candidate.cursor;
            size_t pos=full||moves.empty()?0:moves.size()+1;
            while(pos<line.size()){
                auto end=line.find(' ',pos);
                if(candidate.cursor>=2048||!playUci(candidate,line.substr(pos,end-pos))){
                    if(candidate.cursor>before)candidate.undo(candidate.cursor-before);
                    return false;
                }
                if(end==string::npos)break;
                pos=end+1;
            }
            if(full)game=std::move(rebuilt);
            moves=line;countMaterial();
            claimAt=0;gone=false;
        }
        if((full&&!ready)||!same||st!=status||ms[0]!=clocks[0]||ms[1]!=clocks[1]){
            clocks[0]=ms[0];clocks[1]=ms[1];stamp=now;
        }
        ready=true;status=st;ended=st!="started"&&st!="created";
        if(!same||ended)pending.clear();
        ownUndo=json_is_true(get(s,side==1?"wtakeback":"btakeback"));
        otherUndo=json_is_true(get(s,side==1?"btakeback":"wtakeback"));
        ownDraw=json_is_true(get(s,side==1?"wdraw":"bdraw"));
        otherDraw=json_is_true(get(s,side==1?"bdraw":"wdraw"));
        if(ended)result=winner=="white"?1:winner=="black"?2:
            (st=="draw"||st=="stalemate"||st=="insufficientMaterialClaim"||st=="outoftime"||st=="timeout")?3:0;
        return true;
    }
    premium::LibraryGame archive()const{
        premium::LibraryGame out;auto& m=out.meta;
        if(!ended||!result)return out;
        m.source=premium::Source::Lichess;m.id=localId(id);m.site="https://lichess.org/game/"+id;
        m.event=rated?"Lichess rated":"Lichess casual";if(!date.empty())m.date=date;
        m.white=players[0].empty()?"White":players[0];m.black=players[1].empty()?"Black":players[1];
        m.outcome=result;m.humanSide=side;m.timeControl=tc;
        for(int i=0;i<2;i++)m.remaining[i]=clocks[i];
        for(size_t i=1;i<=game.cursor;i++)out.moves.push_back(game.positions[i].last);
        return out;
    }
};
}
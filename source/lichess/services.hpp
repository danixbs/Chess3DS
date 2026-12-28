#include "../edition.hpp"
#pragma once
#include "session.hpp"
#include <sstream>
namespace services {
using namespace lichess;
using std::vector;
enum Screen {PuzzleMenu,Topics,Activity,Dashboard,Retry,Permissions,Channels,Television,
             Explore,Endings,ConfirmRating,Bots,AI,Studies,Chapters,Chapter};
enum class Fetch {Idle,Guard,Batch,Post,Activity,Dashboard,Replay,Puzzle,Tablebase,Cloud,Explorer,Study};
struct Item {string title,note,id;int value=0;};
inline constexpr const char* angles[]={"mix","mate","mateIn1","mateIn2","fork","pin","skewer","discoveredAttack",
    "opening","middlegame","endgame","promotion","defensiveMove","sacrifice"};
inline constexpr const char* channels[]={"best","bullet","blitz","rapid","classical"};
inline constexpr const char* channelNames[]={"Top rated","Bullet","Blitz","Rapid","Classical"};
inline constexpr const char* periods[]={"7 days","30 days","90 days","1 year"};
inline constexpr int days[]={7,30,90,365};
inline constexpr int page=54;
inline bool puzzleId(const string& s){
    return s.size()==5&&s.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789")==string::npos;
}
inline int number(json_t* p,const char* key,int fallback=-1){
    auto v=get(p,key);
    if(!json_is_number(v))return fallback;
    double d=json_number_value(v);
    return d>=-1000000000&&d<=1000000000?int(std::round(d)):fallback;
}
inline string clean(const string& text,size_t max=58){
    string out;
    for(unsigned char c:text){if(out.size()>=max)break;if(c>=32&&c<127)out+=char(c);}
    return out;
}
inline bool solvedRound(json_t* p,const string& id,bool win,string& rating,string& delta){
    auto rounds=get(p,"rounds");
    if(json_array_size(rounds)!=1)return false;
    auto r=json_array_get(rounds,0);
    if(str(r,"id")!=id||!json_is_boolean(get(r,"win"))||bool(json_is_true(get(r,"win")))!=win)return false;
    auto g=get(p,"glicko");
    int current=number(g,"rating"),diff=number(r,"ratingDiff",-9999);
    if(current>0)rating=to_string(current)+(json_is_true(get(g,"provisional"))?"?":"");
    if(diff!=-9999)delta=(diff>0?"+":"")+to_string(diff);
    return true;
}
inline bool replayTask(json_t* p,tactics::Task& out){
    tactics::Task task;task.id=str(p,"id");task.rating=number(p,"rating");
    auto line=get(p,"solution");auto size=json_array_size(line);
    if(!puzzleId(task.id)||task.rating<=0||!size||size>31||!(size%2))return false;
    chess::Position pos;int half,full;string error;
    if(!chess::parseFen(str(p,"fen"),pos,half,full,error)||!tactics::validBoard(pos))return false;
    task.game.reset(pos,full);
    for(size_t i=0;i<size;i++){
        auto v=json_array_get(line,i);chess::Move m;
        if(!json_is_string(v)||!tactics::uci(task.game.current(),json_string_value(v),m)||!task.game.play(m))return false;
    }
    task.game.cursor=0;out=std::move(task);return true;
}
inline bool activity(const string& body,vector<Item>& rows,const string& find={}){
    std::istringstream input(body);string line;rows.clear();
    while(std::getline(input,line)&&rows.size()<30){
        if(line.empty())continue;
        auto obj=parse(line);auto p=obj.get(),task=get(p,"puzzle");
        string id=str(task,"id");if(!puzzleId(id)||!json_is_boolean(get(p,"win")))return false;
        if(!find.empty()&&id!=find)continue;
        bool won=json_is_true(get(p,"win"));
        rows.push_back({string(won?"Solved":"Missed")+"  #"+id,dateOf(p,"date")+"  /  "+num(task,"rating"),id,won});
    }
    return true;
}
inline bool safeTheme(const string& s){
    return !s.empty()&&s.size()<=40&&s.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789")==string::npos;
}
inline string escape(const string& value){
    const char* h="0123456789ABCDEF";string out;
    for(unsigned char c:value){
        if(isalnum(c)||c=='-'||c=='_'||c=='.')out+=c;
        else{out+='%';out+=h[c>>4];out+=h[c&15];}
    }
    return out;
}
inline string fen(const chess::Position& p){return chess::toFen(p);}
struct Service {
    Screen screen=PuzzleMenu;
    Fetch job=Fetch::Idle,next=Fetch::Idle,afterDaily=Fetch::Idle;
    int row=0,period=1,channel=0,source=0,filter=0;
    string root=C3_ROOT "/";
    string message,rating,change,pending,owner,theme="mix",path;
    bool rated=false,won=false,awaiting=false,checkingResult=false;
    vector<Item> items;
    chess::Game game;
    int selected=-1,focus=52,promotion=-1;
    bool flipped=false;
    Ms due=0;
    string key,summary,detail,studyId,studyText;
    vector<size_t> chapterOffsets;int chapter=0;
    bool puzzleScreen=false,fromReview=false,localFallback=false;
    int lesson=0,level=1,color=0,time=0;
    void setEnding();
    string expected;
    bool tvLive=false;
    string players[2],clockText[2],tvRank[2];
    int watchRetry=0;
    string lastFen,openingName;
    vector<Item> cache;
    string cacheKey;
    

    bool taskPage(int p)const{return puzzleScreen&&(p==tactics::PlayBoard||p==tactics::ChoosePiece);}



    int count()const{
        switch(screen){
            case PuzzleMenu:return 5;
            case Bots:return 2;
            case AI:return 4;
            case Permissions:case ConfirmRating:return 2;
            case Topics:return sizeof(angles)/sizeof(*angles);
            case Channels:return 5;
            default:return int(items.size());
        }
    }
    bool busy()const{return job!=Fetch::Idle||afterDaily!=Fetch::Idle;}
    void show(Screen s){
        screen=s;afterDaily=Fetch::Idle;row=0;items.clear();message.clear();selected=-1;promotion=-1;due=0;
    }
    bool board()const{return screen==Explore||screen==Endings||screen==Television||screen==Chapter;}
    void account(const string& id){
        if(id==owner)return;
        owner=id;rating.clear();change.clear();pending.clear();awaiting=false;checkingResult=false;
        items.clear();message.clear();
        if(id.empty()||!online::validName(id))return;
        pending=online::readLink(journal());
        if(!puzzleId(pending))pending.clear();
    }
    string journal()const{return root+"puzzle-"+owner+".pending";}
    bool mark(const string& id){
        if(!puzzleId(id)||!pending.empty()||owner.empty()||!online::writeLink(journal(),id))return false;
        pending=id;return true;
    }
    void resolve(){
        if(!pending.empty()&&online::writeLink(journal(),{}))pending.clear();
    }
};
}

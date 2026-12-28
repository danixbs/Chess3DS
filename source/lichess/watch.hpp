#pragma once
#include "services.hpp"
namespace services {
inline string outcomes(json_t* data){
    int64_t w=number(data,"white"),b=number(data,"black"),d=number(data,"draws");
    if(w<0||b<0||d<0)return "-";
    int64_t n=w+b+d;
    if(!n)return "0 games";
    return to_string(n)+"   "+to_string(100*w/n)+"% / "+to_string(100*d/n)+"% / "+to_string(100*b/n)+"%";
}
inline bool readTV(Service& s,json_t* p){
    auto d=get(p,"d");string type=str(p,"t");
    if(type!="featured"&&type!="fen")return false;
    string raw=str(d,"fen"),error;
    chess::Position pos;int half=0,full=1;
    if(!chess::parseFen(raw,pos,half,full,error)||!tactics::validBoard(pos))return false;
    if(type=="featured"){
        auto people=get(d,"players");
        if(json_array_size(people)!=2||!gameId(str(d,"id")))return false;
        for(int i=0;i<2;i++){
            auto who=json_array_get(people,i),user=get(who,"user");
            int side=str(who,"color")=="black";
            s.players[side]=str(user,"name");
            s.tvRank[side]=str(user,"title")+" "+num(who,"rating");
            s.clockText[side]=num(who,"seconds")+" s";
        }
        s.game.reset(pos,full);s.key=str(d,"id");s.tvLive=true;
        return true;
    }
    if(s.key.empty())return false;
    auto& g=s.game;auto saved=g.cursor;g.cursor=g.moves.size();
    if(!tactics::sameBoard(pos,g.current())){
        if(g.cursor>=512||!playUci(g,str(d,"lm"))||!tactics::sameBoard(pos,g.current())){
            g.reset(pos,full);s.tvLive=true;
        }
    }
    if(!s.tvLive)g.cursor=std::min(saved,g.moves.size());
    s.clockText[0]=num(d,"wc")+" s";s.clockText[1]=num(d,"bc")+" s";
    return true;
}
inline constexpr const char* lessonTitles[]={"Queen mate","Rook mate","Pawn race","Opposition","Promotion","Basic mate"};
inline void Service::setEnding(){
    static constexpr const char* boards[]={
        "7k/8/5K2/8/4Q3/8/8/8 w - - 0 1",
        "7k/8/6K1/8/8/8/8/R7 w - - 0 1",
        "8/6k1/8/8/P7/8/6K1/8 w - - 0 1",
        "8/4k3/8/4K3/4P3/8/8/8 w - - 0 1",
        "8/1P4k1/8/6K1/8/8/8/8 w - - 0 1",
        "6k1/5ppp/8/8/8/2K5/8/R7 w - - 0 1"
    };
    string error;int h,f;chess::Position p;
    if(chess::parseFen(boards[lesson],p,h,f,error))game.reset(p,f);
    selected=-1;items.clear();summary.clear();detail.clear();message.clear();
    due=nowMs()+500;
}
}

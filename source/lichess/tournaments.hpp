#pragma once
#include "data.hpp"

namespace lichess {
struct Tournament {
    string id,name,clock,players,round;
    bool swiss=false;
    int group=0;
    Ms deadline=0;
    bool decode(json_t* e,int category,Ms now,int64_t utc,bool isSwiss=false){
        swiss=isSwiss;group=category;
        id=str(e,"id");name=str(e,swiss?"name":"fullName").substr(0,72);
        // The small system font lacks the mathematical rating-limit glyph.
        for(auto pair:{std::pair<const char*,const char*>{"\xE2\x89\xA4","<= "},{"\xE2\x89\xA5",">= "}}){
            size_t i=name.find(pair.first);
            if(i!=string::npos)name.replace(i,3,pair.second);
        }
        auto tc=get(e,"clock");
        if(!gameId(id)||name.empty()||!json_is_number(get(tc,"limit"))||!json_is_number(get(tc,"increment")))return false;
        int limit=int(std::clamp(json_number_value(get(tc,"limit")),0.0,86400.0));
        clock=(limit%60?to_string(limit)+"s":to_string(limit/60))+"+"+num(tc,"increment");
        players=num(e,"nbPlayers");
        if(swiss){
            if(str(e,"variant")!="standard")return false;
            group=str(e,"status")=="finished"?2:str(e,"status")=="created"?1:0;
            round="Round "+num(e,"round")+" / "+num(e,"nbRounds");
            return true;
        }
        auto seconds=get(e,category==1?"secondsToStart":"secondsToFinish");
        auto ts=get(e,category==1?"startsAt":"finishesAt");
        if(json_is_integer(seconds)&&json_integer_value(seconds)>=0&&json_integer_value(seconds)<31536000)
            deadline=now+1000*json_integer_value(seconds);
        else if(utc>0&&json_is_integer(ts)&&json_integer_value(ts)>utc)
            deadline=now+Ms(json_integer_value(ts)-utc);
        return str(get(e,"variant"),"key")=="standard";
    }
    string timing(Ms now)const{
        if(group==2)return "Finished";
        if(swiss)return round;
        if(!deadline)return group==1?"Upcoming":"Live";
        if(now>=deadline)return "Refresh for status";
        auto seconds=(deadline-now+999)/1000;
        return string(group==1?"Starts in ":"Left ")+to_string(seconds/60)+":"+(seconds%60<10?"0":"")+to_string(seconds%60);
    }
    string path()const{return string(swiss?"/api/swiss/":"/api/tournament/")+id;}
};
struct Ranking {string name,number,score;};
struct TournamentService {
    std::vector<Tournament> schedule[3];
    std::vector<Ranking> leaders,standings;
    std::vector<Archive> exports;
    Tournament selected;
    Ms updated=0;
    int group=0,offset=0,speed=0,rankPage=0;
    static constexpr const char* tabs[]={"Live","Upcoming","Finished"};
    static constexpr const char* modes[]={"rapid","blitz","bullet","classical"};
    string watchId,watchNames,watchClock[2],swissId;
    chess::Position position;
    bool received=false;
    bool calendar(json_t* p,Ms now,int64_t utc){
        const char* keys[]={"started","created","finished"};
        for(auto key:keys)if(!json_is_array(get(p,key)))return false;
        for(int i=0;i<3;i++){
            schedule[i].clear();
            auto list=get(p,keys[i]);
            for(size_t j=0;j<json_array_size(list)&&schedule[i].size()<64;j++){
                Tournament t;
                if(t.decode(json_array_get(list,j),i,now,utc))schedule[i].push_back(t);
            }
        }
        updated=now;offset=0;return true;
    }
    bool arena(json_t* p,Ms now){
        if(str(p,"id")!=selected.id)return false;
        standings.clear();watchId.clear();rankPage=0;
        if(json_is_true(get(p,"isFinished")))selected.group=2;
        if(json_is_integer(get(p,"nbPlayers")))selected.players=num(p,"nbPlayers");
        auto remaining=get(p,"secondsToFinish");
        if(selected.group!=2&&json_is_integer(remaining)&&json_integer_value(remaining)>=0&&json_integer_value(remaining)<604800){
            selected.group=0;selected.deadline=now+1000*json_integer_value(remaining);
        }
        auto arr=get(get(p,"standing"),"players");if(!json_array_size(arr))arr=get(p,"podium");
        for(size_t i=0;i<json_array_size(arr)&&i<12;i++){
            auto u=json_array_get(arr,i);string name=str(u,"name");
            if(online::validName(name))standings.push_back({name,num(u,"rank"),num(u,"score")});
        }
        auto f=get(p,"featured");
        if(selected.group==0&&gameId(str(f,"id"))){
            watchId=str(f,"id");watchNames=str(get(f,"white"),"name")+" - "+str(get(f,"black"),"name");
        }else if(selected.group==0){
            auto d=json_array_get(get(p,"duels"),0);
            if(gameId(str(d,"id"))){
                watchId=str(d,"id");auto players=get(d,"p");
                watchNames=str(json_array_get(players,0),"n")+" - "+str(json_array_get(players,1),"n");
            }
        }
        return true;
    }
    bool ranking(json_t* p){
        auto list=get(p,"users");if(!json_is_array(list))return false;
        leaders.clear();offset=0;
        for(size_t i=0;i<json_array_size(list)&&i<20;i++){
            auto user=json_array_get(list,i);auto name=str(user,"username");
            if(online::validName(name))leaders.push_back({name,to_string(i+1),num(get(get(user,"perfs"),modes[speed]),"rating")});
        }
        return true;
    }
    bool records(const string& body,bool swiss){
        Lines lines;
        if(swiss){standings.clear();rankPage=0;}
        else{exports.clear();offset=0;}
        auto record=[&](string&& text){
            auto obj=parse(text);if(!obj)return false;
            if(swiss){
                auto p=obj.get();auto name=str(p,"username");
                auto points=get(p,"points");
                if(online::validName(name)&&json_is_number(points)&&standings.size()<12){
                    char score[20];snprintf(score,sizeof score,"%g",json_number_value(points));
                    standings.push_back({name,num(p,"rank"),score});
                }
            }else{
                Archive g;if(exports.size()<12&&g.decode(obj.get(),true))exports.push_back(std::move(g));
            }
            return true;
        };
        return lines.feed(body.data(),body.size(),record)&&lines.feed("\n",1,record);
    }
    bool observe(json_t* p){
        if(!str(p,"id").empty()){
            auto variant=str(get(p,"variant"),"key");
            if(str(p,"id")!=watchId||(!variant.empty()&&variant!="standard"&&variant!="fromPosition"))return false;
            if(!get(p,"fen"))return true;
        }
        string err;int half=0,full=0;chess::Position next;
        if(!chess::parseFen(str(p,"fen"),next,half,full,err)||!tactics::validBoard(next))return false;
        auto move=str(p,"lm");
        if(move.size()>=4){
            int a=chess::parseSquare(move[0],move[1]),b=chess::parseSquare(move[2],move[3]);
            if(a>=0&&b>=0&&a<64&&b<64)next.last={a,b,chess::Queen};
        }
        position=next;received=true;watchClock[0]=num(p,"wc");watchClock[1]=num(p,"bc");return true;
    }
};
}

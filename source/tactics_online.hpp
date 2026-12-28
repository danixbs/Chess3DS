#pragma once
#include "tactics_daily.hpp"
#include "online_data.hpp"
#include <ctime>

namespace tactics {
inline bool decodeDay(const string& body,Task& task){
    using namespace online;
    if(body.empty()||body.size()>65536)return false;
    auto json=parse(body);
    auto puzzle=get(json.get(),"puzzle"),game=get(json.get(),"game");
    if(!json_is_object(puzzle)||!json_is_object(game))return false;
    auto ply=get(puzzle,"initialPly"),rating=get(puzzle,"rating");
    if(!json_is_integer(ply)||!json_is_integer(rating)||json_integer_value(ply)<0||
       json_integer_value(ply)>=1024||json_integer_value(rating)<1||json_integer_value(rating)>5000)return false;
    DailyInput input;
    input.initialPly=int(json_integer_value(ply));input.rating=int(json_integer_value(rating));
    auto field=[](json_t* v,string& s){
        if(!json_is_string(v)||json_string_length(v)>32768)return false;
        s=json_string_value(v);return s.size()==json_string_length(v);
    };
    if(!field(get(game,"pgn"),input.pgn)||!field(get(puzzle,"id"),input.id))return false;
    if(get(puzzle,"fen")&&!field(get(puzzle,"fen"),input.fen))return false;
    if(get(puzzle,"lastMove")&&!field(get(puzzle,"lastMove"),input.lastMove))return false;
    auto list=[&](const char* key,std::vector<string>& items,size_t limit){
        auto a=get(puzzle,key);
        if(!json_is_array(a)||json_array_size(a)>limit)return false;
        items.resize(json_array_size(a));
        for(size_t i=0;i<items.size();i++)if(!field(json_array_get(a,i),items[i]))return false;
        return true;
    };
    return list("solution",input.solution,31)&&list("themes",input.themes,80)&&input.build(task);
}
inline string calendar(unsigned day){
    if(!day)return "-";
    // SD timestamps and daily rotation follow console time. Convert the 1900 epoch to Unix days.
    time_t when=(int64_t(day)-25567)*86400;
    auto stamp=std::gmtime(&when);char buf[20]{};
    if(!stamp||!std::strftime(buf,sizeof(buf),"%d.%m.%Y",stamp))return "-";
    return buf;
}
struct DailyCache {
    Task task;
    uint64_t checkedAt=0,attemptedAt=0;
    bool savingError=false,pending=false,offline=false;
    string base;
    static constexpr uint64_t oneDay=86400000;
    static unsigned date(uint64_t ms){return unsigned(ms/oneDay);}
    bool fresh(uint64_t now)const{return !task.id.empty()&&date(checkedAt)==date(now);}
    bool due(uint64_t now,bool manual=false)const{
        if(pending||!now)return false;
        if(attemptedAt&&now>=attemptedAt&&now-attemptedAt<120000)return false;
        // A server-side rotation can lag behind the console's midnight.
        // Failed checks do not keep trying every two minutes while the menu stays open.
        if(!manual&&offline&&now>=attemptedAt&&now-attemptedAt<3600000)return false;
        return manual||!fresh(now)||now<checkedAt||now-checkedAt>=6*3600000;
    }
    void restore(const string& prefix){
        base=prefix;
        for(auto suffix:{"",".bak"}){
            auto cache=fetchFile(base+"daily.cache"+suffix,65600);
            if(cache.size()<13)continue;
            uint32_t sum;uint64_t t;
            memcpy(&sum,cache.data(),4);memcpy(&t,cache.data()+4,8);
            if(sum==hashBytes(cache.data()+4,cache.size()-4)&&decodeDay(cache.substr(12),task)){
                checkedAt=t;break;
            }
        }
        auto stamp=fetchFile(base+"daily.query",8);
        if(stamp.size()==8)memcpy(&attemptedAt,stamp.data(),8);
    }
    void begin(uint64_t now){
        attemptedAt=now;pending=true;
        savingError=!put(base+"daily.query",&now,sizeof(now));
    }
    bool receive(const string& json,uint64_t now){
        pending=false;Task next;
        if(!decodeDay(json,next)){offline=true;return false;}
        if(next.id==task.id&&(next.game.positions[0].board!=task.game.positions[0].board||
            next.game.positions[0].side!=task.game.positions[0].side)){offline=true;return false;}
        string blob(12,'\0');memcpy(blob.data()+4,&now,8);blob+=json;
        uint32_t sig=hashBytes(blob.data()+4,blob.size()-4);memcpy(blob.data(),&sig,4);
        savingError=!put(base+"daily.cache",blob.data(),blob.size());
        checkedAt=now;offline=false;task=std::move(next);return true;
    }
};
}

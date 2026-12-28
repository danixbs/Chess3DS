#pragma once
#include <cstdint>
namespace premium {
struct TimeControl { int minutes, increment; };
inline constexpr TimeControl controls[]={{0,0},{3,0},{5,0},{10,0},{15,0},{3,2},{5,3},{10,5}};
inline constexpr int controlCount=8;
struct ClockCore {
    uint64_t remaining[2]{},last=0;
    int runningSide=0, increment=0, expired=0;
    void startControl(TimeControl c,uint64_t now){
        remaining[0]=remaining[1]=uint64_t(c.minutes)*60000;
        increment=c.increment;last=now;runningSide=0;expired=0;
    }
    void startAt(int minutes,uint64_t now){startControl({minutes,0},now);}
    int syncAt(uint64_t now,int side,bool running,bool enabled){
        if(expired)return expired;
        if(enabled&&runningSide&&now>=last){
            int i=runningSide==1?0:1;
            uint64_t dt=now-last;
            remaining[i]=dt>=remaining[i]?0:remaining[i]-dt;
            if(!remaining[i]){expired=runningSide;runningSide=0;last=now;return expired;}
        }
        last=now;runningSide=enabled&&running?side:0;
        return 0;
    }
    // Call only after a legal move, before starting the opponent's clock.
    int completeMove(uint64_t now,int movedSide,bool enabled){
        int loser=syncAt(now,movedSide,true,enabled);
        if(loser)return loser;
        if(enabled)remaining[movedSide==1?0:1]+=uint64_t(increment)*1000;
        runningSide=enabled?-movedSide:0;
        return 0;
    }
    void stop(){runningSide=0;}
};
}

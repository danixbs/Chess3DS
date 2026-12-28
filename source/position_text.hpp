#pragma once
#include "chess.hpp"
namespace chess {
inline std::string toFen(const chess::Position& p){
    std::string out;int blank=0;
    for(int i=0;i<64;i++){
        int v=p.board[i];
        if(!v)blank++;
        if((v||i%8==7)&&blank){out+=char('0'+blank);blank=0;}
        if(v)out+=(v>0?" PNBRQK":" pnbrqk")[std::abs(v)];
        if(i%8==7&&i<63)out+='/';
    }
    out+=p.side>0?" w ":" b ";
    if(!p.rights)out+='-';
    for(int i=0;i<4;i++)if(p.rights&(1<<i))out+="KQkq"[i];
    return out+" "+chess::square(p.ep)+" "+std::to_string(p.halfmoves)+" "+std::to_string(p.fullmove);
}
}

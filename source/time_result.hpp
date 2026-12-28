#pragma once
#include "chess.hpp"
namespace premium {
inline constexpr unsigned finalBoardMs = 1500;
// A flag fall is drawn if the opponent cannot possibly checkmate.
inline int timeoutOutcome(const chess::Position& p,int loser){
    int winner=-loser,own=0,other=0,ownType=0,bishopColor=-1;
    bool bishopsOnly=true,sameColor=true;
    for(int i=0;i<64;i++){
        int v=p.board[i],type=std::abs(v);
        if(!v||type==chess::King)continue;
        if(v*winner>0){own++;ownType=type;}else other++;
        if(type!=chess::Bishop)bishopsOnly=false;
        else{
            int color=(i/8+i%8)%2;
            if(bishopColor>=0&&color!=bishopColor)sameColor=false;
            bishopColor=color;
        }
    }
    if(!own||(own==1&&!other&&(ownType==chess::Bishop||ownType==chess::Knight))||
       (bishopsOnly&&sameColor))return 3;
    return winner==1?1:2;
}
}

#pragma once
#include "chess.hpp"
#include <sstream>
namespace chess {
inline const char* initialFen="rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
inline bool fenNumber(const std::string& s,int& n){
    if(s.empty()||s.size()>7)return false;
    n=0;for(char c:s){if(c<'0'||c>'9')return false;n=n*10+c-'0';}return true;
}
inline bool parseFen(const std::string& fen,Position& p,int& half,int& full,std::string& error){
    std::istringstream in(fen);std::string board,turn,castle,ep,h,f,extra;
    if(!(in>>board>>turn>>castle>>ep>>h>>f)||(in>>extra)||!fenNumber(h,half)||!fenNumber(f,full)||full<1){
        error="Invalid FEN fields";return false;
    }
    Position q;q.board.fill(0);q.rights=0;q.ep=-1;q.last={};
    int rank=0,file=0,wk=0,bk=0,wp=0,bp=0;
    const std::string pieces="PNBRQK";
    bool digit=false;
    for(char c:board){
        if(digit&&c>='1'&&c<='8'){error="Adjacent FEN digits";return false;}
        digit=c>='1'&&c<='8';
        if(c=='/'){if(file!=8||rank>=7){error="Invalid FEN rank";return false;}rank++;file=0;continue;}
        if(c>='1'&&c<='8'){file+=c-'0';if(file>8){error="Invalid FEN rank";return false;}continue;}
        bool white=c>='A'&&c<='Z';char upper=white?c:char(c-'a'+'A');
        auto k=pieces.find(upper);
        if(k==std::string::npos||file>=8||rank>=8||(!white&&(c<'a'||c>'z'))){error="Invalid FEN piece";return false;}
        int v=int(k)+1;if(v==Pawn){if(rank==0||rank==7){error="Pawn on last rank";return false;}if(white)wp++;else bp++;}
        if(v==King){if(white)wk++;else bk++;}
        q.board[rank*8+file++]=white?v:-v;
    }
    if(rank!=7||file!=8||wk!=1||bk!=1||wp>8||bp>8){error="Invalid FEN board";return false;}
    if(turn!="w"&&turn!="b"){error="Invalid FEN side";return false;}q.side=turn=="w"?1:-1;
    if(castle!="-"){
        for(char c:castle){
            int bit=c=='K'?1:c=='Q'?2:c=='k'?4:c=='q'?8:0;
            if(!bit||(q.rights&bit)){error="Invalid castling rights";return false;}q.rights|=bit;
        }
        if(((q.rights&3)&&q.board[60]!=King)||((q.rights&12)&&q.board[4]!=-King)||
           ((q.rights&1)&&q.board[63]!=Rook)||((q.rights&2)&&q.board[56]!=Rook)||
           ((q.rights&4)&&q.board[7]!=-Rook)||((q.rights&8)&&q.board[0]!=-Rook)){
            error="Castling rook or king missing";return false;
        }
    }
    if(ep!="-"){
        if(ep.size()!=2||ep[0]<'a'||ep[0]>'h'||ep[1]!=(q.side==1?'6':'3')){error="Invalid en passant square";return false;}
        q.ep=parseSquare(ep[0],ep[1]);
        if(half||q.board[q.ep-8*q.side]||q.board[q.ep]||q.board[q.ep+8*q.side]!=-q.side*Pawn){error="Invalid en passant pawn";return false;}
    }
    if(q.check(-q.side)){error="Side not to move is in check";return false;}
    for(int s:{1,-1}){
        int count[7]{},bishops[2]{};
        for(int i=0;i<64;i++)if(q.board[i]*s>0){
            int v=q.board[i]*s;++count[v];
            if(v==Bishop)++bishops[(i/8+i%8)&1];
        }
        int needed=count[Pawn]+std::max(0,count[Queen]-1)+std::max(0,count[Rook]-2)
            +std::max(0,count[Knight]-2)+std::max(0,bishops[0]-1)+std::max(0,bishops[1]-1);
        if(needed>8){error="Impossible material";return false;}
    }
    q.halfmoves=half;q.fullmove=full;
    p=q;return true;
}
}
